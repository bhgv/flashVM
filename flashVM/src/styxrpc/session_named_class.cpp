/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exchange complete authored cell snapshots on Styx and restore returned leases.
 * RU: Передавать полные снимки классовых ячеек по Styx и восстанавливать возвращённые аренды.
 */
#include "session_named_class.hpp"
#include "../capi/local_class_wire.hpp"
#include "../capi/local_class_cell.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/serialization.h"
#include "../../ports/channel_sync.h"
#include "flashvm/worker.h"
#include "styxrpc/named_cell.h"
#include <cstdlib>
#include <cstring>
#include <new>

extern "C"
{
#include "client.h"
#include "managed_values.h"
#include "wire_wait.h"
}

#ifdef STYXRPC_HAS_AUTHORED_GRAPH_CELLS
namespace
{


/* EN: Own the creator fid and the exact connection for one published native cell.
 * RU: Владеть fid создателя и точным соединением для опубликованной нативной ячейки. */
struct ClassWire : FVM_ClassCellWire
{
    ClassWire *next;      /* Next published route, under the port registry lock. */
    FVM_LocalCell *cell;  /* Borrowed until retirement removes this route. */
    StyxClient *client;   /* Owned connection pin. */
    StyxRpcVfsFile *fid;  /* Exact creator endpoint, owned until retirement. */
    bool writable;      /* Cleared after an unacknowledged or failed creator write. */
    unsigned char token[STYXRPC_CELL_TOKEN]; /* Registry identity of this lease. */
};

ClassWire *published = NULL; /* Routes visible on their exact issuers, under the port registry lock. */


/* EN: Encode the graph with its issuer serial. The caller owns the buffer.
 * RU: Закодировать граф с номером выдачи. Буфером владеет вызывающий код. */
FVM_Result encode_snapshot(const FVM_ClassCellSnapshot *copy, unsigned char *&frame, size_t &size)
{
    if (copy && copy->size > STYXRPC_NAMED_MAX - STYXRPC_CELL_GRAPH_PREFIX)
    {
        return FVM_UNSUPPORTED;
    }
    size = copy ? STYXRPC_CELL_GRAPH_PREFIX + copy->size : 1;
    frame = static_cast<unsigned char *>(std::malloc(size));
    if (!frame)
    {
        return FVM_OUT_OF_MEMORY;
    }
    frame[0] = copy ? STYXRPC_NAMED_AUTHORED_GRAPH : STYXRPC_NAMED_NULL;
    if (copy)
    {
        uint64_t marker = copy->marker;
        for (size_t i = STYXRPC_CELL_GRAPH_PREFIX; i > 1; --i)
        {
            frame[i - 1] = static_cast<unsigned char>(marker);
            marker >>= 8;
        }
        std::memcpy(frame + STYXRPC_CELL_GRAPH_PREFIX, copy->data, copy->size);
    }
    return FVM_OK;
}


/* EN: Match the entire graph, then use only locally retained class bindings.
 * RU: Сверить весь граф и использовать только локально удержанные привязки классов. */
FVM_Result select_snapshot(const unsigned char *frame, size_t size, FVM_ClassCellSnapshot *const *candidates,
                           size_t count, FVM_ClassCellSnapshot *&selected)
{
    if (size == 1 && frame[0] == STYXRPC_NAMED_NULL)
    {
        selected = NULL;
        return FVM_OK;
    }
    StyxRpcNamedField graph;
    uint64_t marker;
    if (styxrpc_cell_graph(frame, size, &marker, &graph))
    {
        for (size_t i = 0; i < count; ++i)
        {
            FVM_ClassCellSnapshot *copy = candidates[i];
            if (copy && copy->marker == marker && copy->size == graph.size &&
                !std::memcmp(copy->data, graph.bytes, graph.size))
            {
                selected = copy;
                return FVM_OK;
            }
        }
    }
    return FVM_ERROR;
}


/* EN: Sample the graph on a temporary fid, including after a lost creator acknowledgement.
 * RU: Прочитать граф через временный fid, в том числе после потери подтверждения создателя. */
FVM_Result read_snapshot(FVM_ClassCellWire *base, FVM_Context *context, FVM_ClassCellSnapshot *const *candidates,
                         size_t count, FVM_ClassCellSnapshot *&selected)
{
    ClassWire &wire = *static_cast<ClassWire *>(base);
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    unsigned char *frame = NULL;
    size_t size = 0;
    const StyxRpcIoOutcome read = styxrpc_cell_read_until(wire.client, wire.token, &frame, &size,
        worker ? fvm_styxrpc_worker_stopped : NULL, worker);
    const FVM_Result status = read == STYXRPC_IO_OK ? select_snapshot(frame, size, candidates, count, selected) : FVM_ERROR;
    std::free(frame);
    return status;
}


/* EN: Publish a complete graph through the creator fid. After a failed
 * transfer, leave the result to fresh reads and retire further creator writes.
 * RU: Опубликовать полный граф через fid создателя. После ошибки передачи
 * оставить определение результата чтению и запретить дальнейшие записи. */
FVM_Result write_snapshot(FVM_ClassCellWire *base, FVM_Context *context, const FVM_ClassCellSnapshot *copy)
{
    ClassWire &wire = *static_cast<ClassWire *>(base);
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    if (!wire.writable || (worker && fvm_styxrpc_worker_stopped(worker)))
    {
        return FVM_UNSUPPORTED;
    }
    unsigned char *frame;
    size_t size;
    const FVM_Result encoded = encode_snapshot(copy, frame, size);
    if (encoded != FVM_OK)
    {
        return encoded;
    }
    wire.writable = styxrpc_cell_set(wire.fid, frame, size) == STYXRPC_IO_OK;
    std::free(frame);
    return wire.writable ? FVM_OK : FVM_ERROR;
}


/* EN: Withdraw the back-reference before freeing the cell. Defer the clunk.
 * RU: Снять обратную привязку до освобождения ячейки. Отложить clunk. */
void close_wire(FVM_ClassCellWire *base)
{
    ClassWire *wire = static_cast<ClassWire *>(base);
    fvm_port_registry_lock();
    ClassWire **link = &published;
    while (*link != wire)
    {
        link = &(*link)->next;
    }
    *link = wire->next;
    fvm_port_registry_unlock();
    styxrpc_vfs_close(wire->fid, 1);
    styxclientfree(wire->client);
    delete wire;
}


/* EN: Acquire a creator fid with its initial snapshot. Register
 * the route only after success, while the caller still owns cell.
 * RU: Получить fid создателя с начальным снимком. Зарегистрировать маршрут
 * после успеха, пока вызывающий владеет cell. */
FVM_Result open_wire(FVM_Context *context, FVM_LocalCell *cell, const void *issuer,
                     const FVM_ClassCellSnapshot *copy,
                     FVM_ClassCellWire *&out)
{
    StyxClient *client = const_cast<StyxClient *>(static_cast<const StyxClient *>(issuer));
    ClassWire *wire = new (std::nothrow) ClassWire;
    if (!wire || !styxclientretain(client))
    {
        delete wire;
        return FVM_OUT_OF_MEMORY;
    }
    unsigned char *frame;
    size_t size;
    const FVM_Result encoded = encode_snapshot(copy, frame, size);
    if (encoded != FVM_OK)
    {
        styxclientfree(client);
        delete wire;
        return encoded;
    }
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    const StyxRpcIoOutcome opened = styxrpc_cell_create_typed_until(client, STYXRPC_CELL_AUTHORED_GRAPH,
        frame, size, wire->token, &wire->fid, worker ? fvm_styxrpc_worker_stopped : NULL, worker);
    std::free(frame);
    if (opened != STYXRPC_IO_OK)
    {
        styxclientfree(client);
        delete wire;
        return FVM_ERROR;
    }
    wire->issuer = issuer;
    wire->client = client;
    wire->cell = cell;
    wire->read = read_snapshot;
    wire->write = write_snapshot;
    wire->close = close_wire;
    wire->writable = true;
    fvm_port_registry_lock();
    wire->next = published;
    published = wire;
    fvm_port_registry_unlock();
    out = wire;
    return FVM_OK;
}


struct Publication
{
    StyxClient *issuer;    /* Borrowed issuing registry until publish returns. */
    unsigned char *token;  /* Caller-owned output, staged before the slot is bound. */
};


/* EN: Publish or reuse the route before replacing the original data slot.
 * RU: Опубликовать или использовать маршрут до замены исходного слота данных. */
FVM_Result publish_wire(FVM_Context *context, FVM_LocalCell &cell, void *state)
{
    const Publication &publication = *static_cast<const Publication *>(state);
    FVM_ClassCellWire *route = NULL;
    const FVM_Result status = fvm_local_class_wire(context, cell, publication.issuer, open_wire, route);
    if (status == FVM_OK)
    {
        const ClassWire &wire = *static_cast<const ClassWire *>(route);
        std::memcpy(publication.token, wire.token, STYXRPC_CELL_TOKEN);
    }
    return status;
}

/* EN: Own the complete frame; every data read decodes a fresh detached graph.
 * RU: Владеть полным кадром. Каждое чтение data декодирует отдельный граф. */
struct ClassView
{
    size_t size; /* Counted length of the frame immediately after this header. */
};


/* EN: Free the native frame next to the view header.
 * RU: Освободить нативный кадр рядом с заголовком представления. */
void release_view(void *state)
{
    std::free(state);
}


/* EN: Queue a data container once, skipping all native and executable edges.
 * RU: Поставить контейнер данных в очередь один раз, пропуская нативные и исполняемые связи. */
void queue_data(const FVM_Value &value, fvm_detail::map<size_t, bool> &seen,
                fvm_detail::vector<FVM_Object *> &pending)
{
    if (value.type == FVM_VALUE_OBJECT &&
        (value.object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT ||
         value.object->resource_kind == FVM_RESOURCE_OBJECT ||
         value.object->resource_kind == FVM_RESOURCE_ARRAY) &&
        seen.find(reinterpret_cast<size_t>(value.object)) == seen.end())
    {
        seen[reinterpret_cast<size_t>(value.object)] = true;
        pending.push_back(value.object);
    }
}


/* EN: Expose indexed ABC slots on the detached copy through ordinary Object access.
 * RU: Открыть индексированные слоты ABC отделённой копии через обычный доступ Object. */
FVM_Result expose_data(const FVM_Value &value)
{
    try
    {
        fvm_detail::map<size_t, bool> seen;
        fvm_detail::vector<FVM_Object *> pending;
        queue_data(value, seen, pending);
        for (size_t i = 0; i < pending.size(); ++i)
        {
            FVM_Object &node = *pending[i];
            if (node.resource_kind == FVM_RESOURCE_PLAIN_OBJECT)
            {
                node.resource_kind = FVM_RESOURCE_OBJECT;
            }
            for (fvm_movieclip_storage::Slots::const_iterator slot = node.indexed.begin();
                 slot != node.indexed.end(); ++slot)
            {
                queue_data(slot->second, seen, pending);
            }
            for (fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator field = node.properties.begin();
                 field != node.properties.end(); ++field)
            {
                queue_data(field->second, seen, pending);
            }
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Decode the graph without any local class, method, or code bindings.
 * RU: Декодировать граф без локальных привязок классов, методов и кода. */
FVM_Result view_data(FVM_Context *context, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *out, void *state)
{
    const ClassView &view = *static_cast<ClassView *>(state);
    const unsigned char *frame = reinterpret_cast<const unsigned char *>(&view + 1);
    FVM_Value value;
    const FVM_Result decoded = fvm_value_deserialize(context, frame + STYXRPC_CELL_GRAPH_PREFIX,
        view.size - STYXRPC_CELL_GRAPH_PREFIX, &value);
    if (decoded != FVM_OK)
    {
        return decoded;
    }
    const FVM_Result exposed = expose_data(value);
    if (exposed == FVM_OK)
    {
        *out = value;
    }
    return exposed;
}

}
#endif


/* [GC:] EN/RU: See session_named_class.hpp. / См. session_named_class.hpp. */
FVM_Result fvm_named_class_token(FVM_Context *context, const FVM_NamedRoute &route,
                                 const FVM_Value &ref, unsigned char *token)
{
#ifdef STYXRPC_HAS_AUTHORED_GRAPH_CELLS
    Publication publication = {route.client, token};
    FVM_LocalCell *cell = NULL;
    const FVM_Result status = fvm_local_ref_export(context, ref.object, &cell, publish_wire, &publication);
    fvm_local_cell_release(cell);
    if (status == FVM_ERROR || status == FVM_UNSUPPORTED)
    {
        return fvm_styxrpc_managed_fail(context, "cannot publish authored Ref on this Styx session");
    }
    return status;
#else
    (void)route;
    (void)ref;
    (void)token;
    return fvm_styxrpc_managed_fail(context, "authored Ref requires a compatible StyxRPC SDK");
#endif
}


/* [GC:] EN/RU: See session_named_class.hpp. / См. session_named_class.hpp. */
FVM_Result fvm_named_class_alias(FVM_Context *context, const FVM_NamedRoute &route,
                                 const unsigned char *token, FVM_Value *out)
{
#ifdef STYXRPC_HAS_AUTHORED_GRAPH_CELLS
    FVM_LocalCell *cell = NULL;
    FVM_Result status = FVM_NOT_FOUND;
    fvm_port_registry_lock();
    for (ClassWire *wire = published; wire; wire = wire->next)
    {
        if (wire->client == route.client && !std::memcmp(wire->token, token, STYXRPC_CELL_TOKEN))
        {
            cell = wire->cell;
            status = fvm_local_cell_retain(cell);
            break;
        }
    }
    fvm_port_registry_unlock();
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_local_ref_import(context, cell, out);
    fvm_local_cell_release(cell);
    return status;
#else
    (void)context;
    (void)route;
    (void)token;
    (void)out;
    return FVM_NOT_FOUND;
#endif
}

/* [GC:] EN/RU: See session_named_class.hpp. / См. session_named_class.hpp. */
FVM_Result fvm_named_class_view(FVM_Context *context, const unsigned char *frame, size_t size, FVM_Value *out)
{
#ifdef STYXRPC_HAS_AUTHORED_GRAPH_CELLS
    if (!styxrpc_cell_graph(frame, size, NULL, NULL))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *object = NULL;
    const FVM_Result created = fvm_object_create(context, &object);
    if (created != FVM_OK)
    {
        return created;
    }
    FVM_ObjectRootScope root(context, object);
    ClassView *view = static_cast<ClassView *>(std::malloc(sizeof(ClassView) + size));
    if (!view)
    {
        return FVM_OUT_OF_MEMORY;
    }
    view->size = size;
    std::memcpy(view + 1, frame, size);
    object->resource_kind = FVM_RESOURCE_OBJECT;
    object->resource = view;
    object->release_resource = release_view;
    const FVM_Result status = fvm_object_define_accessor_rooted(context, object, "data", view_data, NULL, view, object);
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = object;
    }
    return status;
#else
    (void)context;
    (void)frame;
    (void)size;
    (void)out;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See session_named_class.hpp. / См. session_named_class.hpp. */
FVM_Result fvm_named_class_frame(const FVM_Value &value, unsigned char **frame, size_t *size)
{
#ifdef STYXRPC_HAS_AUTHORED_GRAPH_CELLS
    if (value.type == FVM_VALUE_OBJECT && value.object->release_resource == release_view)
    {
        const ClassView *view = static_cast<const ClassView *>(value.object->resource);
        unsigned char *copy = static_cast<unsigned char *>(std::malloc(view->size));
        if (!copy)
        {
            return FVM_OUT_OF_MEMORY;
        }
        std::memcpy(copy, view + 1, view->size);
        *frame = copy;
        *size = view->size;
        return FVM_OK;
    }
#else
    (void)value;
    (void)frame;
    (void)size;
#endif
    return FVM_NOT_FOUND;
}

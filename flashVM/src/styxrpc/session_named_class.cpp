/* Copyright (c) 2026 bhgv
 * [GC:] EN: Project authored cell markers on Styx and restore returned leases.
 * RU: Передавать маркеры классовых ячеек по Styx и восстанавливать возвращённые аренды.
 */
#include "session_named_class.hpp"
#include "../capi/local_class_wire.hpp"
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

#ifdef STYXRPC_HAS_AUTHORED_CELLS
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


/* EN: Encode marker into a caller-owned scalar frame. Zero represents null.
 * RU: Записать marker в буфер скалярного кадра. Ноль представляет null. */
size_t encode_marker(uint64_t marker, unsigned char *frame)
{
    if (!marker)
    {
        frame[0] = STYXRPC_NAMED_NULL;
        return 1;
    }
    const unsigned char hex[] = "0123456789abcdef";
    frame[0] = STYXRPC_NAMED_TEXT;
    for (size_t i = STYXRPC_CELL_AUTHORED_MARKER; i > 1; --i)
    {
        frame[i - 1] = hex[marker & 15];
        marker >>= 4;
    }
    return STYXRPC_CELL_AUTHORED_MARKER;
}


/* EN: Decode the entire borrowed reply, preserving marker if it is invalid.
 * RU: Декодировать полный заимствованный ответ, сохранив marker при ошибке. */
FVM_Result decode_marker(const unsigned char *frame, size_t size, uint64_t &marker)
{
    if (size == 1 && frame[0] == STYXRPC_NAMED_NULL)
    {
        marker = 0;
        return FVM_OK;
    }
    if (size != STYXRPC_CELL_AUTHORED_MARKER || frame[0] != STYXRPC_NAMED_TEXT)
    {
        return FVM_ERROR;
    }
    uint64_t value = 0;
    for (size_t i = 1; i < size; ++i)
    {
        const unsigned char digit = frame[i];
        if (digit >= '0' && digit <= '9')
        {
            value = (value << 4) | static_cast<unsigned>(digit - '0');
        }
        else if (digit >= 'a' && digit <= 'f')
        {
            value = (value << 4) | static_cast<unsigned>(digit - 'a' + 10);
        }
        else
        {
            return FVM_ERROR;
        }
    }
    if (!value)
    {
        return FVM_ERROR;
    }
    marker = value;
    return FVM_OK;
}


/* EN: Sample the current marker on a temporary fid, including after a lost
 * creator acknowledgement. Worker cancellation abandons only the temporary fid.
 * RU: Прочитать текущий маркер через временный fid, в том числе после потери
 * подтверждения на fid создателя. Отмена задачи закрывает только временный fid. */
FVM_Result read_marker(FVM_ClassCellWire *base, FVM_Context *context, uint64_t &marker)
{
    ClassWire &wire = *static_cast<ClassWire *>(base);
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    unsigned char *frame = NULL;
    size_t size = 0;
    const StyxRpcIoOutcome read = styxrpc_cell_read_until(wire.client, wire.token, &frame, &size,
        worker ? fvm_styxrpc_worker_stopped : NULL, worker);
    const FVM_Result result = read == STYXRPC_IO_OK ? decode_marker(frame, size, marker) : FVM_ERROR;
    std::free(frame);
    return result;
}


/* EN: Commit a checked marker through the creator fid. A failed transfer
 * leaves its outcome for a fresh read and retires further creator writes.
 * RU: Записать проверенный маркер через fid создателя. При ошибке исход
 * выясняется новым чтением, дальнейшие записи через fid запрещаются. */
FVM_Result write_marker(FVM_ClassCellWire *base, FVM_Context *context, uint64_t marker)
{
    ClassWire &wire = *static_cast<ClassWire *>(base);
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    if (worker && fvm_styxrpc_worker_stopped(worker))
    {
        return FVM_ERROR;
    }
    if (!wire.writable)
    {
        return FVM_ERROR;
    }
    unsigned char frame[STYXRPC_CELL_AUTHORED_MARKER];
    const size_t size = encode_marker(marker, frame);
    wire.writable = styxrpc_cell_set(wire.fid, frame, size) == STYXRPC_IO_OK;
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


/* EN: Acquire a creator fid with marker as its initial value. Register
 * the route only after success, while the caller still owns cell.
 * RU: Получить fid создателя с начальным marker. Зарегистрировать маршрут
 * после успеха, пока вызывающий владеет cell. */
FVM_Result open_wire(FVM_Context *context, FVM_LocalCell *cell, const void *issuer, uint64_t marker,
                     FVM_ClassCellWire *&out)
{
    StyxClient *client = const_cast<StyxClient *>(static_cast<const StyxClient *>(issuer));
    ClassWire *wire = new (std::nothrow) ClassWire;
    if (!wire || !styxclientretain(client))
    {
        delete wire;
        return FVM_OUT_OF_MEMORY;
    }
    unsigned char frame[STYXRPC_CELL_AUTHORED_MARKER];
    const size_t size = encode_marker(marker, frame);
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    const StyxRpcIoOutcome opened = styxrpc_cell_create_typed_until(client, STYXRPC_CELL_AUTHORED,
        frame, size, wire->token, &wire->fid, worker ? fvm_styxrpc_worker_stopped : NULL, worker);
    if (opened != STYXRPC_IO_OK)
    {
        styxclientfree(client);
        delete wire;
        return FVM_ERROR;
    }
    wire->issuer = issuer;
    wire->client = client;
    wire->cell = cell;
    wire->read = read_marker;
    wire->write = write_marker;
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
}
#endif


/* [GC:] EN/RU: See session_named_class.hpp. / См. session_named_class.hpp. */
FVM_Result fvm_named_class_token(FVM_Context *context, const FVM_NamedRoute &route,
                                 const FVM_Value &ref, unsigned char *token)
{
#ifdef STYXRPC_HAS_AUTHORED_CELLS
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
#ifdef STYXRPC_HAS_AUTHORED_CELLS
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

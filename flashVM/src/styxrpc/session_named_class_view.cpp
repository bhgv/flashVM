/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose detached authored data while retaining the original snapshot for replay.
 * RU: Показывать отделённые классовые данные, сохраняя исходный снимок для повторной записи.
 */
#include "session_named_class.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/serialization.h"
#include "styxrpc/named_cell.h"
#include <cstdlib>
#include <cstring>
#include <new>

#ifdef STYXRPC_HAS_AUTHORED_GRAPH_CELLS
namespace
{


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
    return fvm_named_class_data(context, frame + STYXRPC_CELL_GRAPH_PREFIX,
        view.size - STYXRPC_CELL_GRAPH_PREFIX, out);
}

}
#endif


/* [GC:] EN/RU: See session_named_class.hpp. / См. session_named_class.hpp. */
FVM_Result fvm_named_class_data(FVM_Context *context, const unsigned char *data, size_t size, FVM_Value *out)
{
#ifdef STYXRPC_HAS_AUTHORED_GRAPH_CELLS
    FVM_Value value;
    const FVM_Result decoded = fvm_value_deserialize(context, data, size, &value);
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
#else
    (void)context;
    (void)data;
    (void)size;
    (void)out;
    return FVM_UNSUPPORTED;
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

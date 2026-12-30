/* Copyright (c) 2026 bhgv
 * [GC:] EN: Prepare and publish private group vectors with bidirectional edges.
 * RU: Подготовить и опубликовать закрытые векторы групп с двусторонними связями.
 */
#include "fte_line_display.hpp"
#include "content_group.hpp"
#include "byte_array.hpp"
#include "host_bindings.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* EN/RU: See content_group.hpp. / См. content_group.hpp. */
FVM_Result group_vector(FVM_Context *context, const FVM_Value *values, size_t count, FVM_Value &out)
{
    if (count > byte_array_limit(context) / sizeof(FVM_Value))
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_ExecutionWorkScope work(context);
    const FVM_Result charged = charge_byte_array(work, count * sizeof(FVM_Value));
    if (charged != FVM_OK)
    {
        return charged;
    }
    FVM_Value created;
    const FVM_Result status = new_vector(context, VectorContentElementType, count, false, created);
    if (status != FVM_OK)
    {
        return status;
    }
    VectorValue &vector = *vector_value(context, created);
    for (size_t i = 0; i < count; ++i)
    {
        vector.elements.set(i, values[i]);
    }
    out = created;
    return FVM_OK;
}


/* [GC:] EN/RU: See content_group.hpp. / См. content_group.hpp. */
FVM_Result stage_group_edit(FVM_Object &group, size_t begin, size_t end,
    const FVM_Value *values, size_t count, FVM_Value &next, FVM_Value *removed)
{
    FVM_Context *context = group.owner;
    const VectorValue *old = group_children(group);
    const size_t size = old ? old->elements.size() : 0;
    const size_t limit = byte_array_limit(context) / sizeof(FVM_Value);
    if (begin > end || end > size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t keep = size - (end - begin);
    if (keep > limit || count > limit - keep)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_ExecutionWorkScope work(context);
    FVM_Result status = charge_byte_array(work, (keep + count) * sizeof(FVM_Value));
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value staged;
    status = new_vector(context, VectorContentElementType, keep + count, false, staged);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, staged.object);
    VectorValue &prepared = *vector_value(context, staged);
    for (size_t i = 0; i < begin; ++i)
    {
        prepared.elements.set(i, old->elements[i]);
    }
    for (size_t i = 0; i < count; ++i)
    {
        prepared.elements.set(begin + i, values[i]);
    }
    for (size_t i = end; i < size; ++i)
    {
        prepared.elements.set(begin + count + i - end, old->elements[i]);
    }
    if (removed)
    {
        status = group_vector(context, end > begin ? old->elements.begin() + begin : 0,
            end - begin, *removed);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    next = staged;
    return FVM_OK;
}


/* [GC:] EN/RU: See content_group.hpp. / См. content_group.hpp. */
void publish_group_edit(FVM_Object &group, size_t begin, size_t end, const FVM_Value &next)
{
    const VectorValue *old = group_children(group);
    for (size_t i = begin; i < end; ++i)
    {
        content_store(*old->elements[i].object, Parent, object(0));
    }
    const VectorValue *prepared = vector_value(group.owner, next);
    for (size_t i = 0; prepared && i < prepared->elements.size(); ++i)
    {
        content_store(*prepared->elements[i].object, Parent, object(&group));
    }
    content_store(group, Children, next);
    invalidate_fte_element(&group);
}


/* [GC:] EN/RU: See content_group.hpp. / См. content_group.hpp. */
FVM_Result make_group_node(FVM_Context *context, const FVM_Value &klass, GlobalNative id,
    const FVM_Object *source, FVM_Value &out)
{
    FVM_Value created;
    const FVM_Result status = new_library_value(context, id, created);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, created.object);
    for (size_t i = 0; i <= Children; ++i)
    {
        created.object->indexed[LibraryFirst + i] = object(0);
    }
    FVM_Value rotation;
    fvm_value_string(&rotation, "rotate0");
    content_store(*created.object, Rotation, rotation);
    content_store(*created.object, Constructor, klass);
    if (source)
    {
        content_store(*created.object, Format, content_slot(*source, Format));
        content_store(*created.object, Mirror, content_slot(*source, Mirror));
        content_store(*created.object, Rotation, content_slot(*source, Rotation));
    }
    out = created;
    return FVM_OK;
}
}


/* [GC:] EN/RU: See content_group.h. / См. content_group.h. */
extern "C" FVM_Result fvm_fte_group_replace(FVM_Context *context, FVM_Object *group,
    long begin, long end, const FVM_Value *inserted, FVM_Value *out)
{
    using namespace fvm_avm2;
    if (!context || !group || !inserted || !out || begin < 0 || end < begin ||
        library_value_id(context, fvm_movieclip_storage::object(group)) != NativeGroupElement ||
        static_cast<size_t>(end) > group_count(*group))
    {
        return FVM_INVALID_ARGUMENT;
    }
    // EN: Null deletes the selected range. RU: Null удаляет выбранный диапазон.
    const VectorValue *source = vector_value(context, *inserted);
    if (inserted->type != FVM_VALUE_NULL && (!source || source->type != VectorContentElementType))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ExecutionWorkScope work(context);
        const FVM_Value *items = source ? source->elements.begin() : 0;
        const size_t count = source ? source->elements.size() : 0;
        FVM_Result status = validate_group_children(*group, items, count, 0);
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Value next;
        FVM_Value removed;
        status = stage_group_edit(*group, static_cast<size_t>(begin), static_cast<size_t>(end),
            items, count, next, &removed);
        if (status == FVM_OK)
        {
            publish_group_edit(*group, static_cast<size_t>(begin), static_cast<size_t>(end), next);
            *out = removed;
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}

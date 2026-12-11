/* Copyright (c) 2026 bhgv
 * [GC:] EN: Store typed AVM2 instance fields on the native clip's managed graph.
 * RU: Хранить типизированные поля экземпляра AVM2 в управляемом графе клипа.
 */
#include "instance.hpp"
#include "class_layout.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cmath>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;

namespace
{
const char InstanceKey[] = "__avm2_instance"; /* Managed slot table on private clip state. */
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
size_t class_index(const FVM_AVM2Movie &movie, const FVM_Value &value)
{
    FVM_Object *klass = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    if (!klass || klass->owner != movie.owner || klass->resource_kind != FVM_RESOURCE_AVM2_CLASS ||
        !klass->resource_result_valid || klass->resource_result.type != FVM_VALUE_OBJECT ||
        klass->resource_result.object != movie.resource)
    {
        return FVM_AVM2_NO_CLASS;
    }
    const Slots::const_iterator index = klass->indexed.find(FVM_AVM2_CLASS_INDEX_SLOT);
    if (index == klass->indexed.end() || index->second.type != FVM_VALUE_NUMBER)
    {
        return FVM_AVM2_NO_CLASS;
    }
    const double n = index->second.number;
    if (!(n >= 0 && n < movie.classes.size()) || std::floor(n) != n)
    {
        return FVM_AVM2_NO_CLASS;
    }
    return static_cast<size_t>(n);
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
Instance instance(const FVM_AVM2Movie &movie, const FVM_Value &value)
{
    Instance result = {0, FVM_AVM2_NO_CLASS};
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != movie.owner)
    {
        return result;
    }
    FVM_Object *receiver = value.object;
    FVM_Object *data = 0, *storage = receiver;
    if (receiver->resource_kind != FVM_RESOURCE_AVM2_INSTANCE &&
        (state(receiver, data) != FVM_OK || private_object(data, InstanceKey, storage) != FVM_OK))
    {
        return result;
    }
    if (!storage->resource_result_valid)
    {
        return result;
    }
    result.index = class_index(movie, storage->resource_result);
    if (result.index != FVM_AVM2_NO_CLASS)
    {
        result.storage = storage;
    }
    return result;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
bool display_node(const FVM_AVM2Movie &movie, const FVM_Value &value)
{
    FVM_Object *data = 0, *library = 0;
    return value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == movie.owner &&
        state(value.object, data) == FVM_OK && private_object(data, "library", library) == FVM_OK &&
        library == movie.library;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result init_instance(FVM_AVM2Movie &movie, FVM_Object *receiver, size_t index, FVM_ExecutionWorkScope &work)
{
    FVM_Object *data = 0, *storage = receiver;
    const Class &klass = movie.classes[index];
    const bool ordinary = klass.base == NativeObject;
    if (klass.scope.empty())
    {
        return FVM_ERROR;
    }
    if (ordinary)
    {
        if (receiver->resource_kind != FVM_RESOURCE_PLAIN_OBJECT)
        {
            return FVM_ERROR;
        }
        receiver->resource_kind = FVM_RESOURCE_AVM2_INSTANCE;
    }
    else
    {
        if (state(receiver, data) != FVM_OK || data->properties.find(InstanceKey) != data->properties.end())
        {
            return FVM_ERROR;
        }
        const FVM_Result result = fvm_object_create(movie.owner, &storage);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_ObjectRootScope retained(movie.owner, storage);
    storage->resource_result = klass.scope.back();
    storage->resource_result_valid = true;
    const Class *lineage[FVM_AVM2_CLASS_DEPTH];
    size_t count = 0;
    for (size_t current = index; current != FVM_AVM2_NO_CLASS; current = movie.classes[current].base_class)
    {
        lineage[count++] = &movie.classes[current];
    }
    while (count)
    {
        const Class &owner = *lineage[--count];
        for (size_t i = owner.first_field; i < owner.first_field + owner.field_count; ++i)
        {
            FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            const Slot &field = movie.fields[i].slot;
            if (field.initialized)
            {
                FVM_Value value = field.initial;
                result = fvm_native_result(movie.owner, coerce_linked(movie, value, field.type, field.value_class), &value);
                if (result != FVM_OK)
                {
                    return result;
                }
                storage->indexed[i] = value;
            }
        }
    }
    if (data)
    {
        data->properties[InstanceKey] = object(storage);
    }
    return FVM_OK;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Value get_field(const FVM_AVM2Movie &movie, const Instance &receiver, size_t slot)
{
    const Slots::const_iterator match = receiver.storage->indexed.find(slot);
    return match == receiver.storage->indexed.end() ? movie.fields[slot].slot.initial : match->second;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result set_field(const FVM_AVM2Movie &movie, const Instance &receiver, size_t slot, const FVM_Value &value, bool init)
{
    const Slot &field = movie.fields[slot].slot;
    if (field.constant && (!init || receiver.storage->indexed.find(slot) != receiver.storage->indexed.end()))
    {
        return FVM_ERROR;
    }
    FVM_Value converted = value;
    const FVM_Result result = fvm_native_result(movie.owner, coerce_linked(movie, converted, field.type, field.value_class), &converted);
    if (result == FVM_OK)
    {
        receiver.storage->indexed[slot] = converted;
    }
    return result;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result coerce_linked(const FVM_AVM2Movie &movie, FVM_Value &value, Type type, size_t klass)
{
    if (type != ClassInstanceType)
    {
        return coerce(movie.owner, value, type);
    }
    if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        default_value(type, value);
        return FVM_OK;
    }
    return matches_instance_type(movie, instance(movie, value).index, klass) ? FVM_OK : FVM_ERROR;
}
}

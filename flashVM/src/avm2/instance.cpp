/* Copyright (c) 2026 bhgv
 * [GC:] EN: Store typed AVM2 instance fields on the native clip's managed graph.
 * RU: Хранить типизированные поля экземпляра AVM2 в управляемом графе клипа.
 */
#include "instance.hpp"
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
const char BaseKey[] = "base_constructed";   /* Marked only by the verified constructor's super call. */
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
    FVM_Object *data = 0, *storage = 0;
    if (state(value.object, data) != FVM_OK || private_object(data, InstanceKey, storage) != FVM_OK ||
        !storage->resource_result_valid)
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
FVM_Result init_instance(FVM_AVM2Movie &movie, FVM_Object *clip, size_t index, FVM_ExecutionWorkScope &work)
{
    FVM_Object *data = 0;
    const Class &klass = movie.classes[index];
    if (state(clip, data) != FVM_OK || klass.scope.empty() || data->properties.find(InstanceKey) != data->properties.end())
    {
        return FVM_ERROR;
    }
    FVM_Object *storage = 0;
    FVM_Result result = fvm_object_create(movie.owner, &storage);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(movie.owner, storage);
    storage->resource_result = klass.scope.back();
    storage->resource_result_valid = true;
    for (size_t i = 0; i < klass.fields.size(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const Slot &field = klass.fields[i];
        if (field.initialized)
        {
            FVM_Value value = field.initial;
            result = fvm_native_result(movie.owner, coerce(movie.owner, value, field.type), &value);
            if (result != FVM_OK)
            {
                return result;
            }
            storage->indexed[i] = value;
        }
    }
    data->properties[InstanceKey] = object(storage);
    return FVM_OK;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result find_member(const FVM_AVM2Movie &movie, const Class &klass, const Property &name,
                        const InstanceMember *&out)
{
    const InstanceMember *candidate = 0;
    for (size_t i = 0; i < name.name_count; ++i)
    {
        const fvm_detail::map<TraitKey, InstanceMember>::const_iterator match =
            klass.members.find(movie.member_names[name.names + i]);
        if (match != klass.members.end())
        {
            if (candidate && candidate != &match->second)
            {
                return FVM_ERROR;
            }
            candidate = &match->second;
        }
    }
    out = candidate;
    return FVM_OK;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Value get_field(const FVM_AVM2Movie &movie, const Instance &receiver, size_t slot)
{
    const Slots::const_iterator match = receiver.storage->indexed.find(slot);
    return match == receiver.storage->indexed.end() ? movie.classes[receiver.index].fields[slot].initial : match->second;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result set_field(const FVM_AVM2Movie &movie, const Instance &receiver, size_t slot, const FVM_Value &value, bool init)
{
    const Slot &field = movie.classes[receiver.index].fields[slot];
    if (field.constant && (!init || receiver.storage->indexed.find(slot) != receiver.storage->indexed.end()))
    {
        return FVM_ERROR;
    }
    FVM_Value converted = value;
    const FVM_Result result = fvm_native_result(movie.owner, coerce(movie.owner, converted, field.type), &converted);
    if (result == FVM_OK)
    {
        receiver.storage->indexed[slot] = converted;
    }
    return result;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result construct_base(const FVM_AVM2Movie &movie, size_t klass, const FVM_Value &receiver)
{
    const Instance target = instance(movie, receiver);
    if (!target.storage || target.index != klass || base_constructed(target))
    {
        return FVM_ERROR;
    }
    target.storage->properties[BaseKey] = number(1);
    return FVM_OK;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
bool base_constructed(const Instance &receiver)
{
    return receiver.storage && receiver.storage->properties.find(BaseKey) != receiver.storage->properties.end();
}
}

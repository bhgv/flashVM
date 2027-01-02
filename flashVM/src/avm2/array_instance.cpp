/* Copyright (c) 2026 bhgv
 * [GC:] EN: Initialize the native Array base and identify the authored slots.
 * RU: Инициализировать нативную базу Array и определять авторские поля.
 */
#include "../gc/common/bulk_property_loss.hpp"
#include "array_instance.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "caller_api_level.hpp"
#include "data_literals.hpp"
#include "host_bindings.hpp"
#include "../capi/table_index_binding.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/numeric_constants.h"
#include "../core/property_lookup.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/property.h"
#include "flashvm/standard.h"
#include <cmath>
#include <cstdio>

namespace fvm_avm2
{

/* EN/RU: See array_instance.hpp. / См. array_instance.hpp. */
bool array_index_name(const FVM_Value &name)
{
    const size_t size = fvm_value_string_size(&name);
    if (name.type != FVM_VALUE_STRING || !size || (size > 1 && name.string[0] == '0'))
    {
        return false;
    }
    unsigned long index = 0;
    for (size_t i = 0; i < size; ++i)
    {
        const char ch = name.string[i];
        if (ch < '0' || ch > '9' || index > (FVM_UINT32_MASK - (ch - '0')) / 10UL)
        {
            return false;
        }
        index = index * 10UL + static_cast<unsigned long>(ch - '0');
    }
    return index < FVM_UINT32_MASK;
}


/* EN/RU: See array_instance.hpp. / См. array_instance.hpp. */
bool array_number_index(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key,
                        unsigned long &index)
{
    if (key.type != FVM_VALUE_NUMBER || key.metatable || receiver.metatable ||
        !(key.number >= 0 && key.number < FVM_UINT32_MAX_NUMBER) ||
        !array_receiver(context, receiver) || receiver.object->resource || receiver.object->metatable)
    {
        return false;
    }
    const unsigned long integer = static_cast<unsigned long>(key.number);
    if (key.number != integer)
    {
        return false;
    }
    index = integer;
    return true;
}


/* [GC:] EN/RU: See array_instance.hpp. / См. array_instance.hpp. */
const FVM_Value *array_own_cell(FVM_Object &array, unsigned long index)
{
    const FVM_Value *const cell = array.indexed.get(index);
    if (!cell || fvm_table_index_binding(*cell))
    {
        return 0;
    }
    if (!array.attributes.empty())
    {
        char name[3 * sizeof(unsigned long) + 1];
        std::sprintf(name, "%lu", index);
        if (!fvm_property_available(array.owner, &array, name))
        {
            return 0;
        }
    }
    return cell;
}


/* [GC:] EN/RU: See array_instance.hpp. / См. array_instance.hpp. */
FVM_Object *array_instance_fields(const FVM_Object *array)
{
    return array && array->resource_kind == FVM_RESOURCE_ARRAY && !array->release_resource ?
        static_cast<FVM_Object *>(array->resource) : 0;
}


/* EN/RU: See array_instance.hpp. / См. array_instance.hpp. */
bool sealed_array(FVM_Object &array)
{
    if (!array_instance_fields(&array))
    {
        return false;
    }
    const FVM_Value value = fvm_movieclip_storage::object(&array);
    const FVM_AVM2Movie *domain = instance_domain(array.owner, value);
    if (!domain)
    {
        return false;
    }
    const Instance target = instance(*domain, value);
    return target.storage && domain->classes[target.index].sealed;
}


/* [GC:] EN/RU: See array_instance.hpp. / См. array_instance.hpp. */
FVM_Result read_sealed_array_element(FVM_ExecutionWorkScope &work, FVM_Object &array,
                                     unsigned long index, FVM_Value &out)
{
    const FVM_Value value = fvm_movieclip_storage::number(index);
    FVM_Value name;
    const FVM_Result status = fvm_value_to_string(array.owner, &value, &name);
    return status == FVM_OK ?
        read_array_subclass(work, fvm_movieclip_storage::object(&array), name, true, out) : status;
}


/* EN/RU: See array_instance.hpp. / См. array_instance.hpp. */
FVM_Result array_arguments(FVM_Context *context, size_t count, const FVM_Value *args,
                           unsigned long &length, bool &length_only)
{
    length_only = count == 1 && args[0].type == FVM_VALUE_NUMBER;
    const double bound = length_only ? args[0].number : static_cast<double>(count);
    if (!(bound >= 0 && bound <= FVM_UINT32_MAX_NUMBER && bound == std::floor(bound)))
    {
        return raise_error(context, NativeRangeError, "Array index is not a positive integer", FVM_AVM2_ARRAY_LENGTH_ERROR);
    }
    length = static_cast<unsigned long>(bound);
    return FVM_OK;
}


/* [GC:] EN/RU: See array_instance.hpp. / См. array_instance.hpp. */
FVM_Result initialize_array_base(Script &script, FVM_Object &array, size_t count, const FVM_Value *args)
{
    unsigned long length = 0;
    bool length_only = false;
    FVM_Result result = array_arguments(script.context, count, args, length, length_only);
    if (result != FVM_OK)
    {
        return result;
    }
    if (length_only || !count)
    {
        if (sealed_array(array))
        {
            return FVM_OK;
        }
        if (array.indexed.empty())
        {
            fvm_value_number(&array.resource_result, length);
            return FVM_OK;
        }
        FVM_Value bound;
        fvm_value_number(&bound, length);
        return fvm_object_set(script.context, &array, "length", &bound);
    }
    FVM_Value staged;
    result = packed_array(script.context, script.work, count, args, staged);
    if (result == FVM_OK)
    {
        fvm_gc_swap_owned_table(script.context, array.indexed, staged.object->indexed);
        fvm_value_number(&array.resource_result, length);
    }
    return result;
}


/* [GC:] EN: Assign an authored Array member. A sealed instance accepts native integer
 * writes without exposing those elements as public properties.
 * RU: Присвоить член авторского Array. Целочисленная запись меняет нативные
 * элементы запечатанного экземпляра без публикации открытых свойств. */
FVM_Result Activation::write_array_subclass(const FVM_Value &receiver, const FVM_Value &key,
                                             const FVM_Value &name, const FVM_Value &value, bool sealed)
{
    if (core_name(name, "length"))
    {
        FVM_Value length = value;
        const FVM_Result result = coerce_operand(length, UIntType, FVM_AVM2_NO_CLASS);
        return result == FVM_OK && !sealed ? set_native(script_.context, receiver, name, length) : result;
    }
    if (!sealed)
    {
        return set_native(script_.context, receiver, name, value);
    }
    if (key.type == FVM_VALUE_NUMBER && key.number >= 0 && key.number <= FVM_INT32_MAX_NUMBER &&
        key.number == std::floor(key.number))
    {
        FVM_Object &array = *receiver.object;
        const unsigned long index = static_cast<unsigned long>(key.number);
        const FVM_Result result = fvm_array_store_own(script_.context, &array, index, value);
        if (result == FVM_OK && array.resource_result.number < index + 1)
        {
            fvm_value_number(&array.resource_result, index + 1);
        }
        return result;
    }
    return raise_error(script_.context, NativeReferenceError, "Cannot create property on sealed Array",
        FVM_AVM2_SEALED_WRITE_ERROR);
}


/* EN/RU: See array_instance.hpp. / См. array_instance.hpp. */
bool array_native_member(const FVM_Value &name, FVM_AVM2ApiProfile level)
{
    return core_name(name, "length") || native_array_method(name) || array_member_arity(name, level) != FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See array_instance.hpp. / См. array_instance.hpp. */
FVM_Result read_array_subclass(FVM_ExecutionWorkScope &work, const FVM_Value &receiver, const FVM_Value &name,
                               bool sealed, FVM_Value &out)
{
    FVM_Context *context = receiver.object->owner;
    if (!sealed || array_native_member(name, caller_api_level(context)))
    {
        return get_native(context, receiver, name, out);
    }
    const size_t size = fvm_value_string_size(&name);
    for (FVM_Object *prototype = receiver.object->prototype; prototype; prototype = prototype->prototype)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        int present = 0;
        status = fvm_object_has_own_bytes(context, prototype, name.string, size, &present);
        if (status != FVM_OK)
        {
            return status;
        }
        if (present)
        {
            return fvm_object_get_bytes(context, prototype, name.string, size, &out);
        }
    }
    return raise_error(context, NativeReferenceError, "Property not found", FVM_AVM2_SEALED_READ_ERROR);
}
}

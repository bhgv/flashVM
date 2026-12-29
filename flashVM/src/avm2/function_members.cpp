/* Copyright (c) 2026 bhgv
 * [GC:] EN: Invoke built-in Function members with rooted, budgeted arguments.
 * RU: Вызывать встроенные методы Function с удержанием и учётом аргументов.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "bound_method.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "../core/numeric_constants.h"
#include "../core/native_lease_internal.hpp"
#include "flashvm/table.h"
#include <cstring>

namespace fvm_avm2
{


/* EN: Recognize names by bytes and length, not zero termination.
 * RU: Сопоставлять имя по байтам и длине, а не терминатору. */
static FunctionMember counted_member(const char *name, size_t size, bool public_name)
{
    if (size == 4 && !std::memcmp(name, "call", size))
    {
        return FunctionCall;
    }
    if (size == 5 && !std::memcmp(name, "apply", size))
    {
        return FunctionApply;
    }
    return public_name && size == 6 && !std::memcmp(name, "length", size) ? FunctionLength : NoFunctionMember;
}


/* EN/RU: See function_members.hpp. / См. function_members.hpp. */
FunctionMember lease_function_member(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != context ||
        !fvm_native_lease_function(receiver.object) || key.type != FVM_VALUE_STRING)
    {
        return NoFunctionMember;
    }
    return counted_member(key.string, fvm_value_string_size(&key), true);
}


/* EN/RU: See function_members.hpp. / См. function_members.hpp. */
FunctionMember function_member(const FVM_AVM2Movie &movie, const FVM_Value &receiver, const Property &binding)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object ||
        (receiver.object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION &&
         !fvm_native_lease_function(receiver.object)))
    {
        return NoFunctionMember;
    }
    const bool public_name = binding.member.type == FVM_VALUE_STRING;
    if (!public_name && !binding.as3_member)
    {
        return NoFunctionMember;
    }
    const char *name = public_name ? binding.member.string : movie.member_names[binding.names].text;
    const size_t size = public_name ? fvm_value_string_size(&binding.member) : movie.member_names[binding.names].length;
    return counted_member(name, size, public_name);
}


/* EN/RU: See function_members.hpp. / См. function_members.hpp. */
FVM_Result function_length(const FVM_Object *function, FVM_Value &out)
{
    if (fvm_native_lease_function(function))
    {
        /* EN: Native variadic ABI has no declared arity. RU: ABI без объявленной арности. */
        fvm_value_number(&out, 0);
        return FVM_OK;
    }
    const size_t arity = core_function_arity(function);
    if (arity != FVM_AVM2_NO_METHOD)
    {
        fvm_value_number(&out, static_cast<double>(arity));
        return FVM_OK;
    }
    const FVM_AVM2Movie *domain = fvm_avm2_domain_plan(function_domain(function));
    const size_t index = function_index(function);
    if (!domain || index >= domain->methods.size())
    {
        return FVM_ERROR;
    }
    fvm_value_number(&out, static_cast<double>(domain->methods[index].parameter_count));
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_function_member(const FVM_Value &function, FunctionMember member, size_t count,
                                            const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = script_.context;
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    if (count)
    {
        receiver = args[0];
    }
    if (member == FunctionCall)
    {
        return call_value(function, receiver, count ? count - 1 : 0, count > 1 ? args + 1 : 0, out);
    }
    if (count > 2)
    {
        return raise_error(context, NativeArgumentError, "Function.apply expects two arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (count < 2 || args[1].type == FVM_VALUE_NULL || args[1].type == FVM_VALUE_UNDEFINED)
    {
        return call_value(function, receiver, 0, 0, out);
    }
    const FVM_Value &list = args[1];
    if (list.type != FVM_VALUE_OBJECT || !list.object || list.object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return raise_error(context, NativeTypeError, "Function.apply expects an Array", FVM_AVM2_APPLY_ARRAY_ERROR);
    }
    FVM_Value length;
    FVM_Result status = fvm_object_get(context, list.object, "length", &length);
    if (status != FVM_OK)
    {
        return status;
    }
    if (length.type != FVM_VALUE_NUMBER || !(length.number >= 0 && length.number <= FVM_UINT32_MAX_NUMBER))
    {
        return FVM_ERROR;
    }
    const size_t size = static_cast<size_t>(length.number);
    if (size > available_ / sizeof(FVM_Value))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<FVM_Value> actual;
    FVM_ValueVectorRootScope roots(context, actual);
    actual.reserve(size);
    for (size_t i = 0; i < size; ++i)
    {
        status = script_.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Value item;
        status = fvm_table_get_index(context, list.object, static_cast<unsigned long>(i), &item);
        if (status != FVM_OK && status != FVM_NOT_FOUND)
        {
            return status;
        }
        actual.push_back(item);
    }
    return invoke_function(context, function.object, receiver, size, size ? actual.begin() : 0,
                           available_ - size * sizeof(FVM_Value), depth_ + 1, script_.work, out);
}
}

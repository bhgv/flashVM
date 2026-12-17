/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode form-query pairs into a managed URLVariables object and serialize public entries.
 * RU: Декодировать пары формы в управляемый URLVariables и сериализовать открытые поля.
 */
#include "url_variables.hpp"
#include "abc_ids.h"
#include "activation.hpp"
#include "core_members.hpp"
#include "data_literals.hpp"
#include "uri_utilities.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"

FVM_Result fvm_avm2_enumerate_own(FVM_Context *, FVM_Object *, bool, FVM_ExecutionWorkScope &, FVM_Object **);

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const int BadPair = 2101; /* A query section lacks the required name/value delimiter. */


/* EN: Append the counted bytes of a rooted encoded query component.
 * RU: Дописать байты удерживаемой закодированной части запроса с учётом длины. */
void append(fvm_detail::vector<char> &buffer, const FVM_Value &part)
{
    const size_t size = fvm_value_string_size(&part);
    for (size_t i = 0; i < size; ++i)
    {
        buffer.push_back(part.string[i]);
    }
}


/* [GC:] EN: Retain a counted query component with literal plus signs replaced by spaces.
 * RU: Удержать часть запроса с длиной, заменив буквальные плюсы пробелами. */
FVM_Result form_component(FVM_Context *context, const char *text, size_t size, FVM_Value &out)
{
    fvm_detail::vector<char> buffer(size);
    for (size_t i = 0; i < size; ++i)
    {
        buffer[i] = text[i] == '+' ? ' ' : text[i];
    }
    const FVM_Result result = fvm_value_string_bytes(&out, size ? buffer.begin() : "", size);
    return fvm_native_result(context, result, &out);
}
}


/* EN/RU: See url_variables.hpp. / См. url_variables.hpp. */
bool url_variables(FVM_Context *context, const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == context &&
        value.object->resource_kind == FVM_RESOURCE_AVM2_URL_VARIABLES;
}


/* EN/RU: See url_variables.hpp. / См. url_variables.hpp. */
size_t url_variables_arity(const FVM_Value &name)
{
    return core_name(name, "decode") ? 1 : core_name(name, "toString") ? 0 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Decode text into the rooted receiver in order.
 * RU: Декодировать text по порядку в удерживаемого получателя. */
static FVM_Result decode_query(FVM_Object &variables, const FVM_Value &text, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = variables.owner;
    fvm_detail::vector<FVM_Value> values(4);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = text;
    const size_t size = fvm_value_string_size(&text);
    size_t start = 0;
    for (size_t i = 0;; ++i)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (i != size && text.string[i] != '&')
        {
            continue;
        }
        const char *separator = static_cast<const char *>(std::memchr(text.string + start, '=', i - start));
        if (!separator)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t middle = separator - text.string;
        result = form_component(context, text.string + start, middle - start, values[1]);
        if (result == FVM_OK)
        {
            result = unescape_multibyte(context, work, values[1], values[2]);
        }
        if (result == FVM_OK)
        {
            result = form_component(context, text.string + middle + 1, i - middle - 1, values[1]);
        }
        if (result == FVM_OK)
        {
            result = unescape_multibyte(context, work, values[1], values[3]);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        result = read_dynamic(&variables, values[2], values[1]);
        if (result == FVM_NOT_FOUND || values[1].type == FVM_VALUE_UNDEFINED)
        {
            result = write_dynamic(context, &variables, values[2], values[3]);
        }
        else if (result == FVM_OK && array_receiver(context, values[1]))
        {
            FVM_Value push, ignored;
            fvm_value_string(&push, "push");
            result = call_array_builtin(context, values[1].object, push, 1, &values[3], ignored);
        }
        else if (result == FVM_OK)
        {
            const FVM_Value pair[] = {values[1], values[3]};
            result = packed_array(context, work, 2, pair, values[1]);
            if (result == FVM_OK)
            {
                result = write_dynamic(context, &variables, values[2], values[1]);
            }
        }
        if (result != FVM_OK || i == size)
        {
            return result;
        }
        start = i + 1;
    }
}


/* [GC:] EN: Translate an invalid query to the public script error.
 * RU: Преобразовать неверный запрос в публичную ошибку скрипта. */
static FVM_Result query_script_result(FVM_Context *context, FVM_Result result)
{
    return result == FVM_INVALID_ARGUMENT ?
        raise_error(context, NativeError, "URLVariables expects URL-encoded name/value pairs", BadPair) : result;
}


/* [GC:] EN/RU: See url_variables.hpp. / См. url_variables.hpp. */
FVM_Result QueryOperation::encode(FVM_Object &variables, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    FVM_Object *keys = 0;
    FVM_Result result = fvm_avm2_enumerate_own(context, &variables, false, frame_.script_.work, &keys);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope keep_keys(context, keys);
    fvm_detail::vector<FVM_Value> values(4);
    FVM_ValueVectorRootScope roots(context, values);
    fvm_detail::vector<char> buffer;
    for (Slots::const_iterator k = keys->indexed.begin(); k != keys->indexed.end(); ++k)
    {
        result = read_dynamic(&variables, k->second, values[0]);
        if (result == FVM_NOT_FOUND)
        {
            continue;
        }
        if (result == FVM_OK)
        {
            result = frame_.call_uri_utility(NativeEscapeMultiByte, 1, &k->second, values[1]);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        const bool array = array_receiver(context, values[0]);
        unsigned long count = 1;
        if (array)
        {
            result = frame_.array_scan_length(values[0], count);
        }
        for (unsigned long i = 0; result == FVM_OK && i < count; ++i)
        {
            result = frame_.script_.work.step();
            if (result != FVM_OK)
            {
                break;
            }
            if (array)
            {
                const Slots &slots = values[0].object->indexed;
                const Slots::const_iterator item = slots.find(i);
                if (item == slots.end())
                {
                    continue;
                }
                values[2] = item->second;
            }
            else
            {
                values[2] = values[0];
            }
            result = frame_.call_uri_utility(NativeEscapeMultiByte, 1, &values[2], values[3]);
            if (result != FVM_OK)
            {
                break;
            }
            if (!buffer.empty())
            {
                buffer.push_back('&');
            }
            append(buffer, values[1]);
            buffer.push_back('=');
            append(buffer, values[3]);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    result = fvm_value_string_bytes(&out, buffer.empty() ? "" : buffer.begin(), buffer.size());
    return fvm_native_result(context, result, &out);
}


/* [GC:] EN/RU: See url_variables.hpp. / См. url_variables.hpp. */
FVM_Result QueryOperation::construct(size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > 1)
    {
        return raise_error(context, NativeArgumentError, "URLVariables expects at most one argument", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Result result = FVM_OK;
    if (count)
    {
        values[0] = args[0];
        result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS);
    }
    if (!count)
    {
        values[0] = object(0);
    }
    return result == FVM_OK ?
        query_script_result(context, new_url_variables(context, frame_.script_.work, values[0], out)) : result;
}


/* [GC:] EN/RU: See url_variables.hpp. / См. url_variables.hpp. */
FVM_Result new_url_variables(FVM_Context *context, FVM_ExecutionWorkScope &work,
                             const FVM_Value &text, FVM_Value &out)
{
    FVM_Object *variables = 0;
    FVM_Result result = fvm_object_create(context, &variables);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, variables);
    variables->resource_kind = FVM_RESOURCE_AVM2_URL_VARIABLES;
    if (text.type == FVM_VALUE_STRING && fvm_value_string_size(&text))
    {
        result = decode_query(*variables, text, work);
    }
    if (result == FVM_OK)
    {
        out = object(variables);
    }
    return result;
}


/* [GC:] EN/RU: See url_variables.hpp. / См. url_variables.hpp. */
FVM_Result QueryOperation::call(FVM_Object &variables, size_t arity, size_t count,
                                         const FVM_Value *args, FVM_Value &out)
{
    if (count != arity)
    {
        return raise_error(frame_.script_.context, NativeArgumentError, "Wrong number of URLVariables arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (!arity)
    {
        return encode(variables, out);
    }
    fvm_detail::vector<FVM_Value> values(1);
    values[0] = args[0];
    FVM_ValueVectorRootScope roots(frame_.script_.context, values);
    const FVM_Result result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS);
    fvm_value_undefined(&out);
    if (result != FVM_OK)
    {
        return result;
    }
    if (values[0].type == FVM_VALUE_NULL)
    {
        return raise_error(variables.owner, NativeTypeError, "URLVariables.decode requires a string",
                           FVM_AVM2_NULL_PROPERTY_ERROR);
    }
    return query_script_result(variables.owner, decode_query(variables, values[0], frame_.script_.work));
}
}

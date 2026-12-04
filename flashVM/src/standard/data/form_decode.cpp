/* Copyright (c) 2026 bhgv
 * EN: Decode form fields for both legacy loadVariables and LoadVars.
 * RU: Разбор полей формы для прежнего loadVariables и нового LoadVars.
 */
#include "data_internal.hpp"
#include "../movieclip_levels.hpp"
#include "../movieclip_storage.hpp"
#include "../../core/native_call_guard.hpp"
#include "../../core/optional_method.hpp"
#include "../../core/string_internal.hpp"
#include "flashvm/stage.h"
#include <new>

namespace
{


/* EN: Decode a hex digit or return -1 for invalid input.
 * RU: Декодировать шестнадцатеричную цифру или вернуть -1 при ошибке. */
int hex(unsigned char value)
{
    if (value >= '0' && value <= '9')
    {
        return value - '0';
    }
    if (value >= 'a' && value <= 'f')
    {
        return value - 'a' + FVM_FORM_HEX_ALPHA;
    }
    if (value >= 'A' && value <= 'F')
    {
        return value - 'A' + FVM_FORM_HEX_ALPHA;
    }
    return -1;
}


/* EN: Decode counted form bytes into out before assigning any script property.
 * RU: Декодировать байты поля в out до изменения свойств объекта. */
FVM_Result decode(const unsigned char *bytes, size_t size, fvm_detail::string &out)
{
    fvm_detail::vector<char> decoded;
    for (size_t i = 0; i < size; ++i)
    {
        unsigned char value = bytes[i];
        if (value == '+')
        {
            value = ' ';
        }
        else if (value == '%')
        {
            if (size - i < FVM_FORM_ESCAPE_BYTES)
            {
                return FVM_INVALID_ARGUMENT;
            }
            int high = hex(bytes[i + 1]), low = hex(bytes[i + 2]);
            if (high < 0 || low < 0)
            {
                return FVM_INVALID_ARGUMENT;
            }
            value = (unsigned char)(high * FVM_FORM_HEX_RADIX + low);
            i += FVM_FORM_ESCAPE_BYTES - 1;
        }
        decoded.push_back((char)value);
    }
    out = fvm_detail::string(decoded.begin(), decoded.size());
    size_t at = 0;
    while (at < out.size())
    {
        unsigned long scalar;
        FVM_Result status = fvm_string_read(out.data(), out.size(), at, scalar);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}


/* EN: Hold decoded bytes for ordered assignment. / RU: Байты поля для присваивания. */
struct Variable
{
    fvm_detail::string name;  /* Counted property key, including decoded NUL. */
    fvm_detail::string value; /* Counted string value. */
};
}


/* [GC:] EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
FVM_Result fvm_data::decode_form(FVM_Context *c, FVM_Object *target, const void *input, size_t size)
{
    if (!c || !target || target->owner != c || (!input && size) || size > FVM_SWF_DEFAULT_LIMIT || c->destroying ||
        c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {


        /* [GC:] Retain the destination and staged string assignments across setter calls. */
        FVM_NativeCallGuard guard(c);
        const unsigned char *bytes = (const unsigned char *)input;
        fvm_detail::vector<Variable> variables;
        size_t fields = 0;
        for (size_t begin = 0; begin < size;)
        {
            if (++fields > FVM_FORM_MAX_FIELDS)
            {
                return FVM_UNSUPPORTED;
            }
            size_t end = begin, equals;
            while (end < size && bytes[end] != '&')
            {
                ++end;
            }
            equals = begin;
            while (equals < end && bytes[equals] != '=')
            {
                ++equals;
            }
            Variable variable;
            FVM_Result r = decode(bytes + begin, equals - begin, variable.name);
            if (r == FVM_OK && equals < end)
            {
                r = decode(bytes + equals + 1, end - equals - 1, variable.value);
            }
            if (r != FVM_OK)
            {
                return r;
            }
            FVM_Value value;
            fvm_value_string_bytes(&value, variable.value.data(), variable.value.size());
            if (fvm_validate_value(c, &value) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            fvm_value_string_bytes(&value, variable.name.data(), variable.name.size());
            if (fvm_validate_value(c, &value) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (!variable.name.empty())
            {
                variables.push_back(variable);
            }
            begin = end < size ? end + 1 : end;
            if (variables.size() > FVM_FORM_MAX_FIELDS)
            {
                return FVM_UNSUPPORTED;
            }
        }
        for (size_t i = 0; i < variables.size(); ++i)
        {
            FVM_Value value;
            fvm_value_string_bytes(&value, variables[i].value.data(), variables[i].value.size());
            FVM_Result r = fvm_object_set_bytes(c, target, variables[i].name.data(), variables[i].name.size(), &value);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        return FVM_OK;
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


/* [GC:] EN: Decode form bytes into a legacy target and notify onData without arguments.
 * RU: Разобрать поля в целевом объекте прежнего загрузчика и вызвать onData без аргументов. */
extern "C" FVM_Result fvm_object_load_variables(FVM_Context *context, FVM_Object *target,
    const void *input, size_t size)
{
    FVM_NativeCallGuard guard(context);
    FVM_Result result = fvm_data::decode_form(context, target, input, size);
    if (result == FVM_OK)
    {
        try
        {
            FVM_Object *data = 0;
            if (fvm_movieclip_storage::state(target, data) == FVM_OK)
            {
                const fvm_movieclip_storage::Properties::iterator level =
                    data->properties.find(FVM_MOVIECLIP_LEVEL_VISIBLE_KEY);
                if (level != data->properties.end())
                {
                    fvm_value_number(&level->second, 1);
                }
            }
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OUT_OF_MEMORY;
        }
        result = fvm_object_call_optional(context, target, "onData");
    }
    return result == FVM_OK ? fvm_stage_request_update(context) : result;
}

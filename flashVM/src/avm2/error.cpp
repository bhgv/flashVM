/* Copyright (c) 2026 bhgv
 * [GC:] EN: Provide the AS3 Error constructor and counted string representation.
 * RU: Предоставить конструктор AS3 Error и строковое представление с длиной.
 */
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/error_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "flashvm/exception.h"
#include <cstring>

namespace fvm_avm2
{


namespace
{
const unsigned long ErrorClassKey = 0; /* Private numeric tag within an Error object. */
const char *const ErrorNames[] = {
    "Error", "ArgumentError", "EvalError", "RangeError", "ReferenceError", "SecurityError",
    "SyntaxError", "TypeError", "URIError", "VerifyError", "flash.errors::IOError", "flash.errors::EOFError",
    "flash.errors::IllegalOperationError", "DefinitionError", "UninitializedError", "flash.errors::InvalidSWFError",
    "flash.errors::MemoryError", "flash.errors::ScriptTimeoutError", "flash.errors::StackOverflowError"
}; /* In GlobalNative/Type declaration order. */


/* EN: Return the local portion of an exact error class name.
 * RU: Вернуть короткую часть точного имени класса ошибки. */
const char *error_local_name(const char *qualified)
{
    const char *separator = std::strchr(qualified, ':');
    return separator ? separator + 2 : qualified;
}
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
GlobalNative error_class(const FVM_Value &name, bool packaged)
{
    const size_t size = fvm_value_string_size(&name);
    for (size_t i = 0; i < sizeof(ErrorNames) / sizeof(ErrorNames[0]); ++i)
    {
        const char *local = error_local_name(ErrorNames[i]);
        if ((local != ErrorNames[i]) == packaged && std::strlen(local) == size &&
            !std::memcmp(local, name.string, size))
        {
            return static_cast<GlobalNative>(NativeError + i);
        }
    }
    return NoNative;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
Type error_type(GlobalNative id)
{
    return id >= NativeError && id <= NativeStackOverflowError ?
        static_cast<Type>(ErrorType + id - NativeError) : AnyType;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
const char *error_class_name(GlobalNative id)
{
    return is_error_type(error_type(id)) ? ErrorNames[id - NativeError] : 0;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
GlobalNative error_value_id(const FVM_Object &error)
{
    if (error.resource_kind != FVM_RESOURCE_ERROR)
    {
        return NoNative;
    }
    const fvm_detail::map<unsigned long, FVM_Value>::const_iterator tag = error.indexed.find(ErrorClassKey);
    return tag != error.indexed.end() && tag->second.type == FVM_VALUE_NUMBER ?
        static_cast<GlobalNative>(NativeError + static_cast<int>(tag->second.number) - ErrorType) : NativeError;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool matches_error(const FVM_Object *object, Type type)
{
    if (object->resource_kind != FVM_RESOURCE_ERROR)
    {
        return false;
    }
    const Type actual = error_type(error_value_id(*object));
    return type == ErrorType || type == actual || (type == IOErrorType && actual == EOFErrorType);
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result construct_error(FVM_Context *context, GlobalNative kind, size_t count, const FVM_Value *args, FVM_Value &out)
{
    const Type type = error_type(kind);
    if (!is_error_type(type) || count > 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value id;
    fvm_value_number(&id, 0);
    FVM_Result result = FVM_OK;
    if (count == 2)
    {
        id = args[1];
        result = coerce(context, id, IntType);
    }
    FVM_Object *error = 0;
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &error);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, error);
    FVM_Value name, message;
    /* EN: Player 9 packaged constructors in this group inherit Error.name.
     * RU: Конструкторы этих пакетных классов в Player 9 наследуют Error.name. */
    fvm_value_string(&name, kind >= NativeInvalidSWFError ? "Error" : error_local_name(error_class_name(kind)));
    fvm_value_string(&message, "");
    if (count)
    {
        message = args[0];
        result = coerce(context, message, StringType);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_set(context, error, "message", &message);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_set(context, error, "name", &name);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_set(context, error, "errorID", &id);
    }
    if (result == FVM_OK)
    {
        fvm_error_attach(context, error);
        fvm_value_number(&error->indexed[ErrorClassKey], type);
        out = fvm_movieclip_storage::object(error);
    }
    return result;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result raise_error(FVM_Context *context, GlobalNative id, const char *message, int number)
{
    FVM_Value args[2], error;
    fvm_value_string(args, message);
    fvm_value_number(args + 1, number);
    const FVM_Result result = construct_error(context, id, 2, args, error);
    return result == FVM_OK ? fvm_exception_raise(context, &error) : result;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result error_to_string(FVM_Context *context, FVM_Object *error, FVM_Value &out)
{
    fvm_detail::vector<FVM_Value> parts(2);
    FVM_ValueVectorRootScope roots(context, parts);
    FVM_Result result = fvm_object_get(context, error, "name", &parts[0]);
    if (result == FVM_OK)
    {
        result = coerce(context, parts[0], StringType, true);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_get(context, error, "message", &parts[1]);
    }
    if (result == FVM_OK)
    {
        result = coerce(context, parts[1], StringType, true);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t message_size = fvm_value_string_size(&parts[1]);
    if (!message_size)
    {
        out = parts[0];
        return FVM_OK;
    }
    const size_t name_size = fvm_value_string_size(&parts[0]);
    const size_t limit = static_cast<size_t>(-1);
    if (name_size > limit - 3 || message_size > limit - 3 - name_size)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<char> joined(name_size + 2 + message_size);
    std::memcpy(joined.begin(), parts[0].string, name_size);
    std::memcpy(joined.begin() + name_size, ": ", 2);
    std::memcpy(joined.begin() + name_size + 2, parts[1].string, message_size);
    result = fvm_value_string_bytes(&out, joined.begin(), joined.size());
    return fvm_native_result(context, result, &out);
}
}

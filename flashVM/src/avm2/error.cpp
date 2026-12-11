/* Copyright (c) 2026 bhgv
 * [GC:] EN: Provide the AS3 Error constructor and counted string representation.
 * RU: Предоставить конструктор AS3 Error и строковое представление с длиной.
 */
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/error_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../core/value_vector_root_scope.hpp"
#include <cstring>

namespace fvm_avm2
{


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result construct_error(FVM_Context *context, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (count > 2)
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
    fvm_value_string(&name, "Error");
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
        out = fvm_movieclip_storage::object(error);
    }
    return result;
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

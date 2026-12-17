/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep URLRequest properties and the VFS admission rules in one place.
 * RU: Хранить свойства URLRequest и правила приёма в VFS в одном модуле.
 */
#include "url_request.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/property.h"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
const unsigned int RequestOptionError = 2008; /* Invalid argument value for a request or its method. */


/* EN: Describe a public request property and the type of its setter.
 * RU: Описать открытое свойство запроса и тип его сеттера. */
struct RequestField
{
    const char *name; /* Exact SDK spelling. */
    Type type;        /* Type applied to assigned values. */
};

const RequestField Fields[] = {
    {"url", StringType}, {"method", StringType}, {"contentType", StringType}, {"digest", StringType},
    {"data", ObjectType}, {"requestHeaders", ArrayType}
}; /* The mounted provider consumes only the VFS path. */


/* EN: Match a counted public property name to stable request metadata.
 * RU: Сопоставить открытое имя с длиной постоянным метаданным запроса. */
const RequestField *field_for(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(Fields) / sizeof(*Fields); ++i)
    {
        if (load_name(name, Fields[i].name))
        {
            return Fields + i;
        }
    }
    return 0;
}


/* EN: Accept the two Player 9 spellings of a GET method.
 * RU: Принимать оба написания метода GET в Player 9. */
bool is_get(const FVM_Value &method)
{
    return load_name(method, "GET") || load_name(method, "get");
}
}


/* [GC:] EN/RU: See url_request.hpp. / См. url_request.hpp. */
FVM_Result construct_url_request(FVM_Context *context, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (count > 1)
    {
        return raise_error(context, NativeArgumentError, "URLRequest expects zero or one argument",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Object *request = 0;
    FVM_Result result = fvm_object_create(context, &request);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, request);
    request->resource_kind = FVM_RESOURCE_AVM2_URL_REQUEST;
    FVM_Value name;
    fvm_value_string(&name, "url");
    result = write_url_request(*request, name, count ? args[0] : object(0));
    FVM_Object *headers = 0;
    if (result == FVM_OK)
    {
        result = fvm_array_create_like(context, 0, 0, &headers, true);
    }
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope keep_headers(context, headers);
        request->properties["requestHeaders"] = object(headers);
        request->properties["data"] = object(0);
        request->properties["digest"] = object(0);
        fvm_value_string(&request->properties["method"], "GET");
        fvm_value_string(&request->properties["contentType"], "application/x-www-form-urlencoded");
        out = object(request);
    }
    return result;
}


/* EN/RU: See url_request.hpp. / См. url_request.hpp. */
FVM_Result read_url_request(FVM_Object &request, const FVM_Value &name, FVM_Value &out)
{
    const RequestField *property = field_for(name);
    return property ? field(&request, property->name, out) : FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See url_request.hpp. / См. url_request.hpp. */
FVM_Result write_url_request(FVM_Object &request, const FVM_Value &name, FVM_Value value)
{
    const RequestField *property = field_for(name);
    if (!property)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result result = coerce(request.owner, value, property->type);
    if (result != FVM_OK)
    {
        return result == FVM_ERROR ?
            raise_error(request.owner, NativeTypeError, "Invalid URLRequest property type", FVM_AVM2_COERCION_ERROR) :
            result;
    }
    if (load_name(name, "method") && !is_get(value) && !load_name(value, "POST") && !load_name(value, "post"))
    {
        return raise_error(request.owner, NativeArgumentError, "Invalid URLRequest method", RequestOptionError);
    }
    return fvm_object_set(request.owner, &request, property->name, &value);
}


/* EN/RU: See url_request.hpp. / См. url_request.hpp. */
FVM_Result url_request_vfs_path(FVM_Object &request, FVM_Value &out)
{
    FVM_Value method, data, digest, headers;
    if (field(&request, "method", method) != FVM_OK || field(&request, "data", data) != FVM_OK ||
        field(&request, "digest", digest) != FVM_OK || field(&request, "requestHeaders", headers) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value length = number(0);
    if (headers.type == FVM_VALUE_OBJECT)
    {
        const FVM_Result status = fvm_object_get(request.owner, headers.object, "length", &length);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (!is_get(method) || data.type != FVM_VALUE_NULL || digest.type != FVM_VALUE_NULL ||
        length.type != FVM_VALUE_NUMBER || length.number != 0)
    {
        return raise_error(request.owner, NativeArgumentError,
            "The VFS loader accepts GET requests without data, digest or headers", RequestOptionError);
    }
    return field(&request, "url", out);
}
}

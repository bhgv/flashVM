/* Copyright (c) 2026 bhgv
 * EN: Keep safe outgoing XML and LoadVars headers with the sender's managed state.
 * RU: Хранение безопасных исходящих заголовков XML и LoadVars вместе с состоянием отправителя.
 */
#include "data_internal.hpp"
#include "../xml/xml_internal.hpp"
#include "../../core/string_internal.hpp"
#include <cstring>

namespace
{
const char headers_key[] = "requestHeaders"; /* Managed private header map on the sender's data state. */
const char content_type_key[] = "content-type";                  /* Canonical override name. */
const char default_type[] = "application/x-www-form-urlencoded"; /* Default XML and LoadVars media type. */
const char *const forbidden[] = { /* Headers reserved by Flash or the host's HTTP framing and credentials. */
    "accept-charset", "accept-encoding", "accept-ranges", "age", "allow", "allowed", "authorization",
    "charge-to", "connect", "connection", "content-length", "content-location",
    "content-range", "cookie", "date", "delete", "etag", "expect", "get", "head", "host", "keep-alive",
    "last-modified", "location", "max-forwards", "options", "origin", "post", "proxy-authenticate",
    "proxy-authorization", "proxy-connection", "public", "put", "range", "referer", "request-range",
    "retry-after", "server", "te", "trace", "trailer", "transfer-encoding", "upgrade",
    "uri", "user-agent", "vary", "via", "warning", "www-authenticate", "x-flash-version"};


/* EN: Lowercase an ASCII letter without depending on the host locale.
 * RU: Привести букву ASCII к нижнему регистру независимо от локали. */
char lower(char byte)
{
    return byte >= 'A' && byte <= 'Z' ? (char)(byte - 'A' + 'a') : byte;
}


/* EN: Validate a counted name, folding case and rejecting reserved names with either separator.
 * RU: Проверить имя заданной длины с учётом регистра и обоих разделителей закрытых имён. */
bool header_name(const char *text, size_t length, fvm_detail::string &key)
{
    if (!length || length > FVM_AVM1_DATA_MAX_HEADER_NAME)
    {
        return false;
    }
    char name[FVM_AVM1_DATA_MAX_HEADER_NAME + 1U], reserved[FVM_AVM1_DATA_MAX_HEADER_NAME + 1U];
    for (size_t i = 0; i < length; ++i)
    {
        const char byte = lower(text[i]);
        if (!byte || !((byte >= 'a' && byte <= 'z') || (byte >= '0' && byte <= '9') ||
            std::strchr("!#$%&'*+-.^_`|~", byte)))
        {
            return false;
        }
        name[i] = byte;
        reserved[i] = byte == '_' ? '-' : byte;
    }
    reserved[length] = 0;
    for (size_t i = 0; i < sizeof(forbidden) / sizeof(forbidden[0]); ++i)
    {
        if (!std::strcmp(reserved, forbidden[i]))
        {
            return false;
        }
    }
    key = fvm_detail::string(name, length);
    return true;
}


/* EN: Test whether a string can be copied into a single bounded HTTP header line.
 * RU: Проверить возможность копирования строки в одну ограниченную строку заголовка HTTP. */
bool header_value(const FVM_Value &value)
{
    if (value.type != FVM_VALUE_STRING || fvm_string_size(value) > FVM_AVM1_DATA_MAX_HEADER_VALUE)
    {
        return false;
    }
    const size_t size = fvm_string_size(value);
    for (size_t i = 0; i < size; ++i)
    {
        const unsigned char byte = (unsigned char)value.string[i];
        if ((byte < ' ' && byte != '\t') || byte == 127)
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Coerce and copy one proposed pair into an unpublished header map.
 * RU: Привести и скопировать одну пару в ещё не опубликованную карту заголовков. */
FVM_Result stage_header(FVM_Context *context, FVM_Object *headers, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Value name_text, value_text;
    FVM_Result result = fvm_exec_to_string(context, &name, &name_text);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_detail::string key;
    if (!header_name(name_text.string, fvm_string_size(name_text), key))
    {
        return FVM_OK;
    }
    result = fvm_exec_to_string(context, &value, &value_text);
    if (result != FVM_OK || !header_value(value_text))
    {
        return result;
    }
    if (headers->properties.size() >= FVM_AVM1_DATA_MAX_HEADERS - 1U &&
        headers->properties.find(key) == headers->properties.end())
    {
        return FVM_OK;
    }
    return fvm_xml::store_text(context, headers, key, value_text.string, fvm_string_size(value_text));
}


/* [GC:] EN: Copy supported pairs from a counted Array, using raw slots without inherited setters.
 * RU: Скопировать пары из массива с известной длиной, читая собственные позиции. */
FVM_Result stage_array(FVM_Context *context, FVM_Object *headers, FVM_Object *array)
{
    const unsigned long elements = 2UL * FVM_AVM1_DATA_MAX_HEADERS;
    FVM_Result result = FVM_OK;
    for (unsigned long i = 0; result == FVM_OK && i < elements; i += 2)
    {
        const fvm_xml::Slots::const_iterator name = array->indexed.find(i);
        const fvm_xml::Slots::const_iterator value = array->indexed.find(i + 1);
        if (name != array->indexed.end() && value != array->indexed.end())
        {
            const FVM_Value next_name = name->second;
            const FVM_Value next_value = value->second;
            result = stage_header(context, headers, next_name, next_value);
        }
    }
    return result;
}
}


/* [GC:] EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
FVM_Result fvm_data::add_header(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *)
{
    FVM_Object *data = state(context, self);
    if (!data || !argc)
    {
        return FVM_OK;
    }
    const bool array = argv[0].type == FVM_VALUE_OBJECT && argv[0].object &&
        argv[0].object->resource_kind == FVM_RESOURCE_ARRAY;
    if (!array && argc < 2)
    {
        return FVM_OK;
    }
    FVM_Object *staged = 0;
    FVM_Result result = fvm_object_create(context, &staged);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *prior = fvm_xml::edge(data, headers_key);
    if (prior)
    {
        staged->properties = prior->properties;
    }
    result = array ? stage_array(context, staged, argv[0].object) : stage_header(context, staged, argv[0], argv[1]);
    if (result == FVM_OK && !staged->properties.empty())
    {
        data->properties[headers_key] = fvm_xml::object(staged);
    }
    return result;
}


/* [GC:] EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
FVM_Result fvm_data::post(FVM_Context *context, FVM_Object *sender, FVM_Object *target, const FVM_Value &url,
    const FVM_Value &body, FVM_Value *out)
{
    fvm_value_boolean(out, 0);
    FVM_Object *data = state(context, sender);
    if (!context->avm1_data.request_ex || !data || !state(context, target) || body.type != FVM_VALUE_STRING ||
        fvm_string_size(body) > FVM_DATA_MAX_BYTES)
    {
        return FVM_OK;
    }
    const char *content_type = 0;
    FVM_AVM1DataHeader outgoing[FVM_AVM1_DATA_MAX_HEADERS];
    unsigned int count = 0;
    FVM_Object *headers = fvm_xml::edge(data, headers_key);
    if (headers)
    {
        for (fvm_xml::Properties::const_iterator i = headers->properties.begin(); i != headers->properties.end(); ++i)
        {
            fvm_detail::string key;
            if (count < FVM_AVM1_DATA_MAX_HEADERS - 1U && header_value(i->second) &&
                header_name(i->first.data(), i->first.size(), key))
            {
                if (key == content_type_key)
                {
                    content_type = i->second.string;
                }
                else
                {
                    outgoing[count].name = i->first.c_str();
                    outgoing[count++].value = i->second.string;
                }
            }
        }
    }
    if (!content_type)
    {
        FVM_Value type;
        const FVM_Result result = fvm_object_get(context, sender, "contentType", &type);
        if (result != FVM_OK)
        {
            return result;
        }
        content_type = header_value(type) && fvm_string_size(type) ? type.string : default_type;
    }
    outgoing[count].name = content_type_key;
    outgoing[count++].value = content_type;
    FVM_AVM1DataRequestInfo request_info = {sizeof(request_info), url.string, fvm_string_size(url), FVM_AVM1_DATA_POST,
        body.string, fvm_string_size(body), outgoing, count, 0};
    return request(context, target, url, out, &request_info);
}

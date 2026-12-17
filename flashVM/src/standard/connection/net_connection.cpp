/* Copyright (c) 2026 bhgv
 * EN: Implement local and HTTP AVM1 NetConnection and owner status callbacks.
 * RU: Локальный и HTTP NetConnection AVM1 и его уведомления у владельца.
 */
#include "net_stream.hpp"
#include "net_remoting.hpp"
#include "rtmp_uri.h"
#include "rtmp_session.hpp"
#include "../../avm2/library_services.hpp"
#include "../../avm2/service_events.hpp"
#include "../../core/object_root_scope.hpp"
#include "../../swf/format_constants.h"
#include "flashvm/movieclip.h"
#include "../super.hpp"
#include "../movieclip_storage.hpp"
#include "../../core/optional_method.hpp"
#include <climits>
#include <cstring>
#include <new>

namespace
{
using namespace fvm_movieclip_storage;
using namespace fvm_net;


/* EN: Destroy the private native state when its owning object is freed.
 * RU: Удалить закрытое нативное состояние при освобождении объекта. */
void release_connection(void *state)
{
    Connection *remote = static_cast<Connection *>(state);
    FVM_Context *context = remote->object->owner;
    Connection **link = &context->avm1_data.connections;
    while (*link && *link != remote)
    {
        link = &(*link)->next;
    }
    if (*link)
    {
        *link = remote->next;
    }
    close_rtmp_session(context, *remote);
    delete remote;
}


/* [GC:] EN: Initialize the instance built from klass, including an existing AS2
 * receiver of a super constructor call. Publish state only after allocation.
 * RU: Инициализировать экземпляр klass или существующего получателя super.
 * Установить состояние только после успешного выделения. */
FVM_Result construct(FVM_Context *context, FVM_Object *self, unsigned count, const FVM_Value *args,
    FVM_Value *out, void *klass)
{
    FVM_Result result = fvm_connections::construct(context, self, count, args, out, klass, true);
    if (result != FVM_OK || connection(context, out->object))
    {
        return result;
    }
    if (out->object == self && self->resource_kind != FVM_RESOURCE_PLAIN_OBJECT &&
        self->resource_kind != FVM_RESOURCE_OBJECT)
    {
        return FVM_OK;
    }
    FVM_Object *storage = 0;
    result = fvm_object_create(context, &storage);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value &uri = storage->properties["uri"];
    fvm_value_undefined(&uri);
    uri.type = FVM_VALUE_NULL;
    FVM_Object *factories = static_cast<FVM_Object *>(klass);
    storage->properties["$solDate"] = factories->properties.find("$solDate")->second;
    storage->properties["$solXML"] = factories->properties.find("$solXML")->second;

    FVM_Object *instance = out->object;
    Connection *state = new (std::nothrow) Connection(instance, storage);
    if (!state)
    {
        return FVM_OUT_OF_MEMORY;
    }
    state->next = context->avm1_data.connections;
    context->avm1_data.connections = state;
    instance->resource_kind = FVM_RESOURCE_NET_CONNECTION;
    instance->resource_result = object(storage);
    instance->resource_result_valid = true;
    instance->resource = state;
    instance->release_resource = release_connection;
    return FVM_OK;
}


/* [GC:] EN: Invalidate traffic and reset locally attached streams before delivering status.
 * RU: Сделать старый трафик недействительным и сбросить локальные потоки до события. */
void invalidate(FVM_Context *context, FVM_Object *self, Connection &state)
{
    if (state.generation < ULONG_MAX)
    {
        ++state.generation;
    }
    state.headers.clear();
    close_rtmp_session(context, state);
    state.local = state.rtmp = state.rtmp_open = false;
    for (FVM_NetStreamState *stream = context->net_streams; stream; stream = stream->next)
    {
        if (stream->connection == self)
        {
            fvm_net::close(*stream);
        }
    }
}


/* EN: Match a lowercase scheme including :// against counted ASCII URL bytes.
 * RU: Сопоставить схему в нижнем регистре и :// с байтами адреса. */
bool scheme(const FVM_Value &url, const char *prefix)
{
    const size_t count = std::strlen(prefix), size = fvm_string_size(url);
    if (size <= count || size > FVM_AMF_PACKET_MAX_NAME)
    {
        return false;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const char ch = url.string[i];
        if ((ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch) != prefix[i])
        {
            return false;
        }
    }
    const char first = url.string[count];
    if (first == '/' || first == '?' || first == '#')
    {
        return false;
    }
    for (size_t i = count; i < size; ++i)
    {
        if (static_cast<unsigned char>(url.string[i]) <= ' ' || url.string[i] == 0x7f)
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Stage a local or HTTP connection, retaining the validated URI without performing I/O.
 * RU: Подготовить локальное или HTTP-соединение и сохранить URI без сетевого ввода-вывода. */
FVM_Result connect(FVM_Context *context, FVM_Object *self, unsigned count, const FVM_Value *args,
    FVM_Value *out, void *)
{
    self = fvm_super_receiver(context, self);
    Connection *state = connection(context, self);
    if (!state)
    {
        return FVM_OK;
    }
    const bool local = !count || args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED;
    const unsigned long generation = state->generation;
    FVM_Value endpoint;
    fvm_value_undefined(&endpoint);
    endpoint.type = FVM_VALUE_NULL;
    bool remote = false, rtmp = false;
    if (!local)
    {
        FVM_Result result = fvm_exec_to_string(context, args, &endpoint);
        if (result != FVM_OK || state->generation != generation)
        {
            return result;
        }
        remote = generation < ULONG_MAX - 1 && (scheme(endpoint, "https://") || scheme(endpoint, "http://"));
        rtmp = generation < ULONG_MAX - 1 && rtmp_allowed(context, endpoint);
        if (!remote && !rtmp)
        {
            fvm_value_undefined(&endpoint);
            endpoint.type = FVM_VALUE_NULL;
        }
    }

    const bool was_remote = state->storage->properties.find("uri")->second.type == FVM_VALUE_STRING &&
        (!state->rtmp || state->rtmp_open);
    FVM_Result result = fvm_object_set(context, state->storage, "uri", &endpoint);
    if (result != FVM_OK)
    {
        return result;
    }
    invalidate(context, self, *state);
    state->local = local;
    state->rtmp = rtmp;
    fvm_value_boolean(out, local || remote || rtmp);
    const unsigned long changed = state->generation;
    if (was_remote)
    {
        result = status(context, self, "NetConnection.Connect.Closed", false);
    }
    if (result != FVM_OK || state->generation != changed || remote)
    {
        return result;
    }
    if (rtmp)
    {
        if (!context->avm1_data.rtmp_transport)
        {
            return FVM_OK;
        }
        const FVM_Value &admitted = state->storage->properties.find("uri")->second;
        result = rtmp_allowed(context, admitted) ? open_rtmp_session(context, *state, admitted) : FVM_UNSUPPORTED;
        if (result == FVM_OK)
        {
            return result;
        }
        state->rtmp = false;
        fvm_value_boolean(out, 0);
        return result == FVM_OUT_OF_MEMORY ? result : status(context, self, "NetConnection.Connect.Failed", true);
    }
    return status(context, self, local ? "NetConnection.Connect.Success" :
        "NetConnection.Connect.Failed", !local);
}


/* [GC:] EN: Close the receiver and invalidate both local streams and remote responses.
 * RU: Закрыть получателя, остановить локальные потоки и отменить удалённые ответы. */
FVM_Result close_connection(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *, void *)
{
    self = fvm_super_receiver(context, self);
    Connection *state = connection(context, self);
    if (!state)
    {
        return FVM_OK;
    }
    FVM_Value &uri = state->storage->properties.find("uri")->second;
    if (!state->local && uri.type != FVM_VALUE_STRING)
    {
        return FVM_OK;
    }
    const bool notify = !state->rtmp || state->rtmp_open;
    fvm_value_undefined(&uri);
    uri.type = FVM_VALUE_NULL;
    invalidate(context, self, *state);
    return notify ? status(context, self, "NetConnection.Connect.Closed", false) : FVM_OK;
}


/* [GC:] EN: Expose the local persistent-connection flag, independent of HTTP requests.
 * RU: Вернуть признак постоянного локального соединения независимо от HTTP-вызовов. */
FVM_Result get_connected(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *out, void *)
{
    Connection *state = connection(context, fvm_super_receiver(context, self));
    if (state)
    {
        fvm_value_boolean(out, state->local || state->rtmp_open);
    }
    return FVM_OK;
}


/* [GC:] EN: Return the registered HTTP URI or null from the native state.
 * RU: Вернуть зарегистрированный URI HTTP или null из нативного состояния. */
FVM_Result get_uri(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *out, void *)
{
    Connection *state = connection(context, fvm_super_receiver(context, self));
    if (state)
    {
        *out = state->storage->properties.find("uri")->second;
    }
    return FVM_OK;
}
}

namespace fvm_net
{


/* EN: Stable connection bindings, with methods preceding properties.
 * RU: Стабильные привязки соединения, методы перед свойствами. */
const fvm_connections::Binding connection_bindings[] = {
    {FVM_NET_CONNECTION_CALLBACK_ID, 0, construct},
    {FVM_NET_CONNECTION_CALLBACK_ID + 1, "connect", connect},
    {FVM_NET_CONNECTION_CALLBACK_ID + 2, "close", close_connection},
    {FVM_NET_CONNECTION_CALLBACK_ID + 5, "call", remoting_call},
    {FVM_NET_CONNECTION_CALLBACK_ID + 6, "addHeader", remoting_header},
    {FVM_NET_CONNECTION_CALLBACK_ID + 3, "connected", get_connected},
    {FVM_NET_CONNECTION_CALLBACK_ID + 4, "uri", get_uri},
    {FVM_NET_CONNECTION_CALLBACK_ID + 7, "isConnected", get_connected},
    {0, 0, 0}};


/* [GC:] EN/RU: See net_remoting.hpp. / См. net_remoting.hpp. */
Connection *connection(FVM_Context *context, FVM_Object *object)
{
    return object && object->owner == context && object->resource_kind == FVM_RESOURCE_NET_CONNECTION &&
        object->release_resource == release_connection ? static_cast<Connection *>(object->resource) : 0;
}


/* EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
bool connected(FVM_Context *context, FVM_Object *object)
{
    Connection *state = connection(context, object);
    return state && state->local;
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
bool rtmp_allowed(FVM_Context *context, const FVM_Value &endpoint)
{
    FVM_Object *root = context->avm1_data.local_rtmp_root;
    if (!root || context->avm1_base_clip != root)
    {
        return false;
    }
    const fvm_detail::string &grant = context->avm1_data.rtmp_endpoint;
    if (endpoint.type != FVM_VALUE_STRING ||
        !fvm_rtmp_target(endpoint.string, fvm_string_size(endpoint), 0, grant.empty() ? 0 : grant.c_str()))
    {
        return false;
    }
    FVM_RTMPAddress address;
    if (!context->avm1_data.rtmp_transport &&
        (!fvm_rtmp_address(endpoint.string, fvm_string_size(endpoint), &address) || address.tls || address.ipv6))
    {
        return false;
    }
    const fvm_connections::Origin source = fvm_connections::origin(context);
    if (source.remote || source.source.empty() || std::strstr(source.source.c_str(), "://"))
    {
        return false;
    }
    FVM_SWFDocumentInfo document;
    document.struct_size = sizeof(document);
    return fvm_movieclip_swf_document_info(context, root, &document) == FVM_OK &&
        document.file_attributes_present && (document.file_attributes & FVM_SWF_FILE_ATTRIBUTES_NETWORK);
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result status(FVM_Context *context, FVM_Object *target, const char *code, bool error, const FVM_Value *details)
{
    FVM_Object *event = 0;
    FVM_Result result = fvm_object_create(context, &event);
    FVM_Value name, level;
    FVM_ObjectRootScope retained(context, event);
    if (result == FVM_OK)
    {
        result = fvm_value_string(&name, code);
    }
    if (result == FVM_OK)
    {
        result = fvm_value_string(&level, error ? "error" : "status");
    }
    if (result == FVM_OK)
    {
        event->prototype = context->object_builtin_prototype;
        /* [GC:] Object-set adopts constant string inputs into the current context. */
        result = fvm_object_set(context, event, "code", &name);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_set(context, event, "level", &level);
    }
    if (result == FVM_OK && details)
    {
        result = fvm_object_set(context, event, "details", details);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_Value input = object(event);
    const fvm_avm2::GlobalNative id = fvm_avm2::service_value_id(context, target);
    if (id == fvm_avm2::NativeNetConnection || id == fvm_avm2::NativeNetStream)
    {
        event->resource_kind = FVM_RESOURCE_OBJECT;
        return fvm_avm2::service_event(*target, fvm_avm2::NativeNetStatusEvent, "netStatus", &input);
    }
    if (id == fvm_avm2::NativeCamera || id == fvm_avm2::NativeMicrophone)
    {
        return fvm_avm2::service_event(*target, fvm_avm2::NativeStatusEvent, "status", &name, &level);
    }
    return fvm_object_call_optional_args(context, target, "onStatus", 1, &input);
}
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep callback clients and host-name permissions on typed connection objects.
 * RU: Хранить клиентов обработчиков и разрешения доменов на типизированных соединениях.
 */
#include "movie_security.hpp"
#include "library_connections.hpp"
#include "builtin_version.hpp"
#include "domain_resource.hpp"
#include "abc_ids.h"
#include "activation.hpp"
#include "bound_method.hpp"
#include "core_members.hpp"
#include "external_classes.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "library_services.hpp"
#include "../standard/external_interface_policy.hpp"
#include "flashvm/exception.h"
#include "flashvm/avm2_net_stream.h"
#include "library_files.hpp"
#include "library_net_options.hpp"
#include "loader_state.hpp"
#include "service_events.hpp"
#include "xml_value.hpp"
#include "../avm1/target_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/connection/local_connection.hpp"
#include "../standard/connection/binary_socket.hpp"
#include "../standard/connection/net_stream.hpp"
#include "../standard/connection/net_remoting.hpp"
#include "../standard/camera.hpp"
#include "../standard/microphone.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/function.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
#include "library_camera.inc"

enum ConnectionSlot
{
    Client,         /* GC edge to an explicitly chosen callback object. */
    SecureDomains,  /* Exact opted-in domains for ordinary senders. */
    InsecureDomains /* Explicit opt-in including senders without TLS. */
};


/* EN: Check a counted domain or wildcard in the receiver's immutable grant table.
 * RU: Проверить точный домен или звёздочку в таблице разрешений получателя. */
bool granted(const FVM_Object *domains, const char *domain)
{
    return domains && (domains->properties.find(domain) != domains->properties.end() ||
                       domains->properties.find("*") != domains->properties.end());
}
}


/* EN/RU: See library_connections.hpp. / См. library_connections.hpp. */
bool net_stream_dispose_admitted(FVM_Context *context)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
    return movie && native_api_level(movie->swf_version, movie->api_profile) >= FVM_AVM2_API_FP11_0;
}


/* EN: Convert selected public spellings to the existing native callback names.
 * RU: Сопоставить открытые имена с существующими обработчиками. */
const char *legacy_service_name(GlobalNative id, const char *name)
{
    if ((id == NativeCamera && !std::strcmp(name, "getCamera")) ||
        (id == NativeMicrophone && (!std::strcmp(name, "getMicrophone") ||
            !std::strcmp(name, "getEnhancedMicrophone"))))
    {
        return "get";
    }
    if (id == NativeCamera && !std::strcmp(name, "currentFPS"))
    {
        return "currentFps";
    }
    if (id == NativeMicrophone && !std::strcmp(name, "silenceTimeout"))
    {
        return "silenceTimeOut";
    }
    if (id == NativeNetStream && !std::strcmp(name, "attachCamera"))
    {
        return "attachVideo";
    }
    return name;
}


/* [GC:] EN/RU: See library_connections.hpp. / См. library_connections.hpp. */
FVM_Object *connection_client(FVM_Object &receiver)
{
    FVM_Object *client = load_object(&receiver, Client);
    return client ? client : &receiver;
}


/* [GC:] EN/RU: See library_connections.hpp. / См. library_connections.hpp. */
FVM_Result call_connection_client(FVM_Object &receiver, const char *name, size_t length,
                                 size_t count, const FVM_Value *args)
{
    FVM_Context *context = receiver.owner;
    FVM_Object *client = connection_client(receiver);
    FVM_ObjectRootScope retained(context, client);
    const FVM_Value target = object(client);
    FVM_ExecutionWorkScope work(context);
    FVM_Value callback;
    FVM_Result result = FVM_NOT_FOUND;
    if (FVM_AVM2Movie *domain = instance_domain(context, target))
    {
        const Instance live = instance(*domain, target);
        const TraitKey key = {domain->public_namespace, name, length};
        const ClassMember *member = inherited_public_member(*domain, live.index, key, ReadMember);
        FVM_Object *root = 0;
        if (live.index != FVM_AVM2_NO_CLASS && member && member->binding == MethodBinding &&
            private_object(domain->library, "root", root) == FVM_OK)
        {
            Script script(context, *domain, domain->classes[live.index].entry, root, work);
            result = bind_method(script, member->target, target, callback);
        }
        else if (!member && live.storage)
        {
            FVM_Value key_value;
            fvm_value_string_bytes(&key_value, name, length);
            result = read_dynamic(live.storage, key_value, callback);
        }
    }
    if (result == FVM_NOT_FOUND)
    {
        result = fvm_object_get_bytes(context, client, name, length, &callback);
    }
    if (result == FVM_NOT_FOUND)
    {
        return FVM_OK;
    }
    if (result != FVM_OK || callback.type != FVM_VALUE_OBJECT)
    {
        return result;
    }
    if (callback.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION)
    {
        return deliver_function(callback.object, count, args, work, &target);
    }
    FVM_Value ignored;
    return callback.object->invocable.callback ?
        fvm_function_invoke(context, callback.object, client, static_cast<unsigned int>(count), args, &ignored) : FVM_OK;
}


/* [GC:] EN/RU: See library_connections.hpp. / См. library_connections.hpp. */
FVM_Result set_connection_client(FVM_Object &receiver, const FVM_Value &value)
{
    FVM_Value client = value;
    const FVM_Result result = coerce(receiver.owner, client, ObjectType);
    if (result != FVM_OK)
    {
        return result;
    }
    if (client.type != FVM_VALUE_OBJECT)
    {
        return raise_error(receiver.owner, NativeTypeError, "Connection client must be an object",
                           FVM_AVM2_DISPLAY_NULL_ARGUMENT);
    }
    receiver.indexed[Client] = client;
    return FVM_OK;
}


/* [GC:] EN/RU: See library_connections.hpp. / См. library_connections.hpp. */
FVM_Result read_connection_field(FVM_Object &receiver, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeCamera)
    {
        return read_capture(receiver, name, out);
    }
    if (id == NativeXmlSocket && core_name(name, "connected"))
    {
        fvm_value_boolean(&out, fvm_connections::binary_socket_connected(receiver));
        return FVM_OK;
    }
    if (id != NativeXmlSocket && core_name(name, "client"))
    {
        out = object(connection_client(receiver));
        return FVM_OK;
    }
    if (id == NativeNetStream && core_name(name, "liveDelay"))
    {
        const FVM_NetStreamState *stream = fvm_net::state(receiver.owner, &receiver);
        const double lead = stream && stream->live_only && stream->rtmp_play && !stream->source_complete &&
            !stream->buffer_ms && !stream->seek_pending ? stream->media.end_time(false) - stream->time : 0;
        out = number(lead > 0 ? lead / FVM_FLV_TIME_SCALE : 0);
        return FVM_OK;
    }
    if (id == NativeNetStream && core_name(name, "videoCodec"))
    {
        const FVM_NetStreamState *stream = fvm_net::state(receiver.owner, &receiver);
        if (stream)
        {
            out = number(stream->media.codec);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See library_connections.hpp. / См. library_connections.hpp. */
FVM_Result grant_local_domains(FVM_Object &receiver, bool insecure, size_t count, const FVM_Value *args)
{
    FVM_Context *context = receiver.owner;
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result result = coerce(context, values[i], StringType);
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t size = fvm_value_string_size(&values[i]);
        if (values[i].type != FVM_VALUE_STRING || !size || size > fvm_local::max_name_bytes ||
            std::memchr(values[i].string, 0, size))
        {
            return raise_error(context, NativeArgumentError, "Invalid LocalConnection domain", 2004);
        }
    }
    const ConnectionSlot slot = insecure ? InsecureDomains : SecureDomains;
    const FVM_Object *previous = load_object(&receiver, slot);
    FVM_Object *next = 0;
    const FVM_Result result = fvm_object_create(context, &next);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, next);
    if (previous)
    {
        next->properties = previous->properties;
    }
    for (size_t i = 0; i < count; ++i)
    {
        char domain[fvm_local::max_name_bytes];
        const size_t size = fvm_value_string_size(&values[i]);
        for (size_t j = 0; j < size; ++j)
        {
            const char ch = values[i].string[j];
            domain[j] = ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch;
        }
        fvm_value_boolean(&next->properties[fvm_detail::string(domain, size)], true);
    }
    receiver.indexed[slot] = object(next);
    return FVM_OK;
}


/* [GC:] EN/RU: See library_connections.hpp. / См. library_connections.hpp. */
bool local_domain_granted(const FVM_Object &receiver, bool insecure, const char *domain)
{
    return granted(load_object(&receiver, InsecureDomains), domain) ||
        (!insecure && granted(load_object(&receiver, SecureDomains), domain));
}


/* [GC:] EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Result ServiceOperation::invoke_legacy(FVM_Object &target, const FVM_Value &receiver, GlobalNative id, bool is_static,
    const FVM_Value &name, const char *method, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = target.owner;
    const ServiceEventFrame delivery(context, frame_.available_, frame_.depth_ + 1);
    FVM_AVM1TargetScope origin(context, frame_.script_.root, false);
    if (id == NativeExternalInterface || (id == NativeSecurity && core_name(name, "loadPolicyFile")) ||
        (id == NativeXmlSocket && core_name(name, "connect")) ||
        (id == NativeNetConnection && core_name(name, "connect") && count && args[0].type != FVM_VALUE_NULL) ||
        (id == NativeFileReference && (core_name(name, "download") || core_name(name, "upload"))))
    {
        const FVM_Result access = check_movie_access(context, false);
        if (access != FVM_OK)
        {
            return access;
        }
    }
    if (id == NativeSecurity && core_name(name, "loadPolicyFile"))
    {
        FVM_Value url = args[0];
        const FVM_Result converted = frame_.coerce_operand(url, StringType, FVM_AVM2_NO_CLASS);
        if (converted != FVM_OK)
        {
            return converted;
        }
        if (url.type == FVM_VALUE_NULL)
        {
            return raise_error(context, NativeTypeError, "Parameter url must be non-null.", 2007);
        }
        return fvm_object_call(context, &target, method, 1, &url, &out);
    }
    if (id == NativeExternalInterface)
    {
        if (!context->avm1_external.callback)
        {
            return raise_error(context, NativeError, "ExternalInterface has no native container", 2067);
        }
        if (core_name(name, "addCallback"))
        {
            FVM_Value values[] = {args[0], object(0), args[1]};
            const FVM_Result converted = frame_.coerce_operand(values[2], FunctionType, FVM_AVM2_NO_CLASS);
            if (converted != FVM_OK)
            {
                return converted;
            }
            FVM_Value accepted;
            const FVM_Result result = fvm_object_call(context, &target, method, 3, values, &accepted);
            fvm_value_undefined(&out);
            return result;
        }
        const FVM_Result result = fvm_object_call(context, &target, method, count, args, &out);
        if (result == FVM_EXCEPTION && !fvm_external_marshall_exceptions(context))
        {
            out = object(0);
            return fvm_exception_clear(context);
        }
        return result;
    }
    if (id == NativeFileReference && core_name(name, "load"))
    {
        return file_load(target, out);
    }
    if (id == NativeFileReference && core_name(name, "save"))
    {
        return file_save(target, count, args, out);
    }
    if (id == NativeFileReference && (core_name(name, "download") || core_name(name, "upload")))
    {
        return file_transfer(target, core_name(name, "upload"), count, args, out);
    }
    if (id == NativeSharedObject && (core_name(name, "getLocal") || core_name(name, "setProperty")))
    {
        return call_shared_local(target, receiver, is_static, count, args, out);
    }
    if (id == NativeSharedObject && is_static && (core_name(name, "deleteAll") || core_name(name, "getDiskUsage")))
    {
        return call_shared_admin(args[0]);
    }
    if (id == NativeSharedObject)
    {
        const FVM_Result shared = call_shared_remote(target, receiver, name, count, args, out);
        if (shared != FVM_NOT_FOUND)
        {
            return shared;
        }
    }
    if (id == NativeNetStream && core_name(name, "play") && count)
    {
        const FVM_NetStreamState *stream = fvm_net::state(context, &target);
        const fvm_net::Connection *remote = stream ? fvm_net::connection(context, stream->connection) : 0;
        const FVM_Result access = remote && remote->rtmp ?
            check_movie_access(context, false) : check_movie_url(context, args[0]);
        if (access != FVM_OK)
        {
            return access;
        }
    }
    if (id == NativeNetStream && core_name(name, "dispose"))
    {
        fvm_value_undefined(&out);
        return fvm_avm2_net_stream_dispose(context, &target);
    }
    if (id == NativeNetStream && count == 1)
    {
        const FVM_Result result = call_net_receive(target, name, args, out);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
    if (id == NativeLocalConnection && (core_name(name, "allowDomain") || core_name(name, "allowInsecureDomain")))
    {
        fvm_value_undefined(&out);
        return grant_local_domains(target, core_name(name, "allowInsecureDomain"), count, args);
    }
    if (id == NativeMicrophone && core_name(name, "setLoopBack"))
    {
        FVM_Value enabled;
        fvm_value_boolean(&enabled, true);
        if (count)
        {
            enabled = args[0];
            const FVM_Result result = coerce(context, enabled, BooleanType);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        fvm_value_undefined(&out);
        return fvm_microphone::set_monitor(target, enabled.boolean != 0);
    }
    if (!is_static && id == NativeCamera)
    {
        const FVM_Result result = configure_capture(target, name, count, args, out);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
    if (is_static && id == NativeCamera && count)
    {
        FVM_Value label = args[0];
        FVM_Result result = frame_.coerce_operand(label, StringType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_object_call(context, &target, method, 0, 0, &out);
        if (result == FVM_OK && out.type == FVM_VALUE_OBJECT && label.type != FVM_VALUE_NULL)
        {
            FVM_Value actual;
            result = fvm_object_get(context, out.object, "name", &actual);
            if (result == FVM_OK && (actual.type != FVM_VALUE_STRING ||
                fvm_value_string_size(&actual) != fvm_value_string_size(&label) ||
                std::memcmp(actual.string, label.string, fvm_value_string_size(&label))))
            {
                out = object(0);
            }
        }
        return result;
    }
    FVM_Value index;
    if (is_static && id == NativeMicrophone && count)
    {
        index = args[0];
        const FVM_Result result = frame_.coerce_operand(index, IntType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
        if (index.number == -1)
        {
            index = number(0);
        }
        args = &index;
    }
    FVM_Value message;
    if (id == NativeNetStream && (core_name(name, "attachAudio") || core_name(name, "attachCamera")))
    {
        message = args[0];
        const FVM_Result result = frame_.coerce_operand(message, core_name(name, "attachAudio") ?
            MicrophoneType : CameraType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
        args = &message;
        count = 1;
    }
    if (id == NativeXmlSocket && core_name(name, "send"))
    {
        if (!fvm_connections::binary_socket_connected(target))
        {
            return raise_error(context, NativeIOError, "XMLSocket is not connected", 2002);
        }
        message = args[0];
        const FVM_Result result = xml_value(context, message) ?
            xml_format(*message.object, true, frame_.script_.work, message) :
            frame_.coerce_operand(message, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!fvm_connections::binary_socket_connected(target))
        {
            return raise_error(context, NativeIOError, "XMLSocket closed during send", 2002);
        }
        args = &message;
    }
    const FVM_Result result = fvm_object_call(context, &target, method, count, args, &out);
    if (result == FVM_OK && id == NativeLocalConnection && core_name(name, "connect"))
    {
        if (out.type != FVM_VALUE_BOOLEAN || !out.boolean)
        {
            return raise_error(context, NativeArgumentError, "LocalConnection name is unavailable", 2082);
        }
        fvm_value_undefined(&out);
    }
    return result;
}
}

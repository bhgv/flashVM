/* Copyright (c) 2026 bhgv
 * EN: Reflect the AMF mode and admitted transport on AS3 network objects.
 * RU: Отражать режим AMF и выданный транспорт в сетевых объектах AS3.
 */
#include "library_net_options.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "slot_records.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/connection/net_remoting.hpp"
#include "../standard/connection/net_stream.hpp"
#include "../standard/connection/rtmp_uri.h"
#include "../standard/movieclip_storage.hpp"
#include <limits>

namespace fvm_avm2
{
namespace
{
using fvm_movieclip_storage::number;
const char ProxyPreference[] = "proxyType"; /* Requested fallback, distinct from the admitted route. */
const unsigned long StreamTransform = 3; /* Traced transform following the private client and permission slots. */
const double MaxRouting = 2;            /* Bound each output coefficient while preserving constant-power pan. */
const int ConnectionRequired = 2126; /* An operation requires a connected NetConnection. */
const int InvalidReceiveRate = 2004; /* receiveVideoFPS requires a finite nonnegative number. */


/* EN: Report only admitted persistent connections, excluding stateless HTTP calls.
 * RU: Учитывать только открытые постоянные соединения, исключая отдельные вызовы HTTP. */
bool connected(const fvm_net::Connection *connection)
{
    return connection && (connection->local || connection->rtmp_open);
}


/* EN: Raise the typed error for a query requiring an open persistent connection.
 * RU: Выдать типизированную ошибку запроса без открытого постоянного соединения. */
FVM_Result disconnected(FVM_Context *context)
{
    return raise_error(context, NativeArgumentError, "NetConnection must be connected", ConnectionRequired);
}


/* EN: Test whether this admitted application uses native RTMPS.
 * RU: Проверить, использует ли выданное приложение нативный RTMPS. */
bool using_tls(const fvm_net::Connection &connection)
{
    const FVM_Value url = connection.storage->properties.find("uri")->second;
    FVM_RTMPAddress address;
    return connection.rtmp_open && url.type == FVM_VALUE_STRING &&
        fvm_rtmp_address(url.string, fvm_value_string_size(&url), &address) && address.tls;
}


/* [GC:] EN: Validate a rooted transform and publish the same coefficients to the audio owner.
 * RU: Проверить удерживаемое преобразование и передать его коэффициенты звуковому владельцу. */
FVM_Result stream_transform(FVM_Object &receiver, const FVM_Value &value)
{
    FVM_Context *context = receiver.owner;
    if (record_value_id(context, value) != NativeSoundTransform)
    {
        return raise_error(context, NativeTypeError, "NetStream needs a SoundTransform", FVM_AVM2_COERCION_ERROR);
    }
    FVM_NetStreamState *stream = fvm_net::state(context, &receiver);
    FVM_Value snapshot;
    FVM_Result result = clone_record(*value.object, 0, snapshot);
    if (result != FVM_OK || !stream)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    FVM_ObjectRootScope retained(context, snapshot.object);
    FVM_Value name, field;
    fvm_value_string(&name, "volume");
    result = read_record(context, snapshot, name, field);
    if (result != FVM_OK)
    {
        return result;
    }
    const double volume = field.number > 0 ? (field.number <= 1 ? field.number : 1) : 0;
    const char *const routes[] = {"leftToLeft", "rightToLeft", "leftToRight", "rightToRight"};
    double gains[FVM_SCRIPT_SOUND_MATRIX_SIZE];
    for (size_t i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        fvm_value_string(&name, routes[i]);
        result = read_record(context, snapshot, name, field);
        if (result != FVM_OK)
        {
            return result;
        }
        const double coefficient = field.number > 0 ? (field.number <= MaxRouting ? field.number : MaxRouting) : 0;
        gains[i] = coefficient * volume;
    }
    /* [GC:] Reserve the publication slot before changing an already audible voice.
     * RU: Зарезервировать слот публикации до изменения активного голоса. */
    if (receiver.indexed.find(StreamTransform) == receiver.indexed.end())
    {
        receiver.indexed[StreamTransform] = fvm_movieclip_storage::object(0);
    }
    result = stream->media.audio.set_gains(context, &receiver, gains);
    if (result == FVM_OK)
    {
        receiver.indexed[StreamTransform] = snapshot;
    }
    return result;
}


/* EN: Read counters and connection encoding from the active native NetStream.
 * RU: Прочитать счётчики и формат соединения из действующего нативного NetStream. */
FVM_Result stream_option(const FVM_NetStreamState &stream, const FVM_Value &name, FVM_Value &out)
{
    FVM_Context *context = stream.object->owner;
    if (core_name(name, "checkPolicyFile"))
    {
        fvm_value_boolean(&out, stream.check_policy);
        return FVM_OK;
    }
    if (core_name(name, "soundTransform"))
    {
        FVM_Object *snapshot = load_object(stream.object, StreamTransform);
        return snapshot ?
            clone_record(*snapshot, 0, out) : construct_record(context, NativeSoundTransform, 0, 0, out);
    }
    if (core_name(name, "objectEncoding"))
    {
        const fvm_net::Connection *connection = fvm_net::connection(context, stream.connection);
        if (!connected(connection))
        {
            return disconnected(context);
        }
        out = number(connection->local ? context->avm1_data.net_encoding : connection->encoding);
    }
    else if (core_name(name, "audioCodec"))
    {
        out = number(stream.media.audio.codec());
    }
    else if (core_name(name, "decodedFrames"))
    {
        out = number(static_cast<double>(stream.media.decoded_frames));
    }
    else if (core_name(name, "currentFPS"))
    {
        out = number(fvm_net::current_fps(stream));
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}
}


/* EN/RU: See library_net_options.hpp. / См. library_net_options.hpp. */
void initialize_net_encoding(FVM_Object &receiver)
{
    if (fvm_net::Connection *connection = fvm_net::connection(receiver.owner, &receiver))
    {
        connection->encoding = receiver.owner->avm1_data.net_encoding;
    }
}


/* [GC:] EN/RU: See library_net_options.hpp. / См. library_net_options.hpp. */
FVM_Result read_net_option(FVM_Object &receiver, GlobalNative id, GlobalNative klass,
                           const FVM_Value &name, FVM_Value &out)
{
    FVM_Context *context = receiver.owner;
    if (klass == NativeNetConnection && core_name(name, "defaultObjectEncoding"))
    {
        out = number(context->avm1_data.net_encoding);
        return FVM_OK;
    }
    if (id == NativeNetStream)
    {
        const FVM_NetStreamState *stream = fvm_net::state(context, &receiver);
        return stream ? stream_option(*stream, name, out) : FVM_NOT_FOUND;
    }
    fvm_net::Connection *connection = id == NativeNetConnection ? fvm_net::connection(context, &receiver) : 0;
    if (!connection)
    {
        return FVM_NOT_FOUND;
    }
    if (core_name(name, "objectEncoding"))
    {
        out = number(connection->encoding);
        return FVM_OK;
    }
    if (core_name(name, ProxyPreference))
    {
        const fvm_connections::Properties::const_iterator stored = connection->storage->properties.find(ProxyPreference);
        if (stored != connection->storage->properties.end())
        {
            out = stored->second;
            return FVM_OK;
        }
        return fvm_value_string(&out, "none");
    }
    const bool tls = core_name(name, "usingTLS");
    if (tls || core_name(name, "connectedProxyType"))
    {
        if (!connected(connection))
        {
            return disconnected(context);
        }
        if (tls)
        {
            fvm_value_boolean(&out, using_tls(*connection));
            return FVM_OK;
        }
        return fvm_value_string(&out, "none");
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See library_net_options.hpp. / См. library_net_options.hpp. */
FVM_Result write_net_option(FVM_Object &receiver, GlobalNative id, const FVM_Value &name,
                            const FVM_Value &value)
{
    FVM_Context *context = receiver.owner;
    if (id == NativeNetStream && core_name(name, "soundTransform"))
    {
        return stream_transform(receiver, value);
    }
    if (id == NativeNetStream && core_name(name, "checkPolicyFile"))
    {
        FVM_NetStreamState *stream = fvm_net::state(context, &receiver);
        FVM_Value typed = value;
        const FVM_Result result = coerce(context, typed, BooleanType);
        if (result == FVM_OK && stream)
        {
            stream->check_policy = typed.boolean != 0;
        }
        return stream ? result : FVM_INVALID_ARGUMENT;
    }
    fvm_net::Connection *connection = fvm_net::connection(context, &receiver);
    const bool class_default = builtin_class_id(context, fvm_movieclip_storage::object(&receiver)) == NativeNetConnection;
    if ((class_default && core_name(name, "defaultObjectEncoding")) ||
        (connection && core_name(name, "objectEncoding")))
    {
        FVM_Value typed = value;
        const FVM_Result result = coerce(context, typed, UIntType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (connection && (connected(connection) || connection->storage->properties.find("uri")->second.type == FVM_VALUE_STRING))
        {
            return raise_error(context, NativeReferenceError, "Connected object encoding is read-only",
                               FVM_AVM2_READ_ONLY_ERROR);
        }
        if (typed.number != FVM_AMF_ENCODING_0 && typed.number != FVM_AMF_ENCODING_3)
        {
            return raise_error(context, NativeArgumentError, "Invalid object encoding", FVM_AVM2_AMF_ENCODING_ERROR);
        }
        unsigned int &encoding = connection ? connection->encoding : context->avm1_data.net_encoding;
        encoding = static_cast<unsigned int>(typed.number);
        return FVM_OK;
    }
    if (connection && core_name(name, ProxyPreference))
    {
        FVM_Value typed = value;
        const FVM_Result result = coerce(context, typed, StringType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!(core_name(typed, "none") || core_name(typed, "HTTP") ||
              core_name(typed, "CONNECT") || core_name(typed, "best")))
        {
            return raise_error(context, NativeArgumentError, "Invalid proxy type", FVM_AVM2_AMF_ENCODING_ERROR);
        }
        return fvm_object_set(context, connection->storage, ProxyPreference, &typed);
    }
    if ((id == NativeNetStream && core_name(name, "objectEncoding")) ||
        (connection && (core_name(name, "connectedProxyType") || core_name(name, "usingTLS"))))
    {
        return raise_error(context, NativeReferenceError, "Read-only network option", FVM_AVM2_READ_ONLY_ERROR);
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See library_net_options.hpp. / См. library_net_options.hpp. */
FVM_Result call_net_receive(FVM_Object &receiver, const FVM_Value &name, const FVM_Value *args, FVM_Value &out)
{
    const bool audio = core_name(name, "receiveAudio"), cadence = core_name(name, "receiveVideoFPS");
    if (!(audio || cadence || core_name(name, "receiveVideo")))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = receiver.owner;
    FVM_Value option = args[0];
    const FVM_Result result = coerce(context, option, cadence ? NumberType : BooleanType);
    if (result != FVM_OK)
    {
        return result;
    }
    if (cadence && !(option.number >= 0 && option.number <= std::numeric_limits<double>::max()))
    {
        return raise_error(context, NativeArgumentError, "Invalid received video frame rate", InvalidReceiveRate);
    }
    FVM_NetStreamState *stream = fvm_net::state(context, &receiver);
    fvm_value_undefined(&out);
    return stream ? fvm_net::receive_track(*stream, audio, !cadence && option.boolean, cadence ? option.number : -1) :
        FVM_INVALID_ARGUMENT;
}
}

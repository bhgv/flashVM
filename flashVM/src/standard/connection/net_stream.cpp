/* Copyright (c) 2026 bhgv
 * EN: Expose buffered file playback through the AVM1 NetStream class.
 * RU: Буферизованное воспроизведение файлов через класс NetStream AVM1.
 */
#include "net_stream.hpp"
#include "net_remoting.hpp"
#include "rtmp_uri.h"
#include "rtmp_session.hpp"
#include "../data/data_internal.hpp"
#include "../movieclip_storage.hpp"
#include "../../core/native_call_guard.hpp"
#include "../../core/object_root_scope.hpp"
#include "flashvm/avm2_net_stream.h"
#include "flashvm/execution.h"
#include "monotonic_port.h"
#include <new>
#include <limits>
#include <cstring>

namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Remove a weak native stream from its owner's list and destroy its buffers.
 * RU: Удалить слабую нативную запись из списка владельца и освободить буферы. */
void release(void *data)
{
    FVM_NetStreamState *stream = static_cast<FVM_NetStreamState *>(data);
    fvm_net::close_rtmp_play(*stream);
    FVM_NetStreamState **link = &stream->object->owner->net_streams;
    while (*link && *link != stream)
    {
        link = &(*link)->next;
    }
    if (*link)
    {
        *link = stream->next;
    }
    delete stream;
}


/* [GC:] EN: Construct a native stream retaining its connection and attached clips in private data.
 * RU: Создать нативный поток с управляемыми связями с соединением и экземплярами Video. */
FVM_Result construct(FVM_Context *context, FVM_Object *self, unsigned count, const FVM_Value *args,
    FVM_Value *out, void *klass)
{
    FVM_NativeCallGuard guard(context);
    const FVM_Result created = fvm_connections::construct(context, self, count, args, out, klass);
    if (created != FVM_OK)
    {
        return created;
    }
    FVM_Object *stream = out->object;
    FVM_Object *connection = count && args[0].type == FVM_VALUE_OBJECT &&
        args[0].object->resource_kind == FVM_RESOURCE_NET_CONNECTION ? args[0].object : 0;
    FVM_Object *targets = 0;
    FVM_Result result = fvm_object_create(context, &targets);
    if (result == FVM_OK)
    {
        result = fvm_data::initialize(context, stream);
    }
    if (result != FVM_OK)
    {
        return result;
    }

    /* [GC:] Trace the private reference set with the regular resource-result graph edge. */
    FVM_Object *storage = 0;
    result = fvm_object_create(context, &storage);
    if (result != FVM_OK)
    {
        return result;
    }
    storage->indexed[0] = object(targets);
    if (connection)
    {
        storage->indexed[1] = object(connection);
    }
    FVM_NetStreamState *state = new (std::nothrow) FVM_NetStreamState(stream, connection, targets);
    if (!state)
    {
        return FVM_OUT_OF_MEMORY;
    }
    stream->resource_kind = FVM_RESOURCE_NET_STREAM;
    stream->resource_result = object(storage);
    stream->resource_result_valid = true;
    stream->resource = state;
    stream->release_resource = release;
    state->next = context->net_streams;
    context->net_streams = state;
    return FVM_OK;
}


/* [GC:] EN: Check whether another stream already uses this RTMP application.
 * RU: Проверить, занят ли текущий адрес RTMP другим потоком. */
bool other_rtmp_stream(FVM_Context *context, FVM_NetStreamState *stream)
{
    for (const FVM_NetStreamState *current = context->net_streams; current; current = current->next)
    {
        if (current != stream && current->connection == stream->connection && current->rtmp)
        {
            return true;
        }
    }
    return false;
}


/* [GC:] EN: Queue a new FLV GET with source resolution left to the host transport.
 * RU: Поставить GET для FLV в очередь, оставив разрешение источника транспорту хоста. */
FVM_Result play(FVM_Context *context, FVM_Object *self, unsigned count, const FVM_Value *args,
    FVM_Value *, void *)
{
    FVM_NetStreamState *stream = fvm_net::state(context, self);
    if (!stream || !count)
    {
        return FVM_OK;
    }
    const unsigned int version = fvm_connections::origin(context).version;
    const fvm_net::Connection *connection = fvm_net::connection(context, stream->connection);
    if (!connection || (!connection->local && !connection->rtmp) || version < FVM_NET_FILE_PLAY_VERSION)
    {
        return fvm_net::status(context, self, "NetStream.Play.Failed", true);
    }
    const unsigned long generation = connection->generation, previous = stream->generation;
    FVM_Value url;
    FVM_Result result = fvm_exec_to_string(context, args, &url);
    if (result != FVM_OK)
    {
        return result;
    }
    if (stream->generation != previous)
    {
        return FVM_OK;
    }
    if (connection->generation != generation)
    {
        return fvm_net::status(context, self, "NetStream.Play.Failed", true);
    }
    char reference[FVM_RTMP_URI_MAX + 1U];
    const bool rtmp = connection->rtmp;
    if (rtmp)
    {
        const FVM_Value &remote = connection->storage->properties.find("uri")->second;
        if (!fvm_net::rtmp_allowed(context, remote) || !fvm_rtmp_segment(url.string, fvm_string_size(url)) ||
            other_rtmp_stream(context, stream))
        {
            return fvm_net::status(context, self, "NetStream.Play.Failed", true);
        }
        if (!connection->rtmp_session)
        {
            const size_t app = fvm_string_size(remote), name = fvm_string_size(url);
            std::memcpy(reference, remote.string, app);
            reference[app] = '/';
            std::memcpy(reference + app + 1U, url.string, name);
            reference[app + 1U + name] = 0;
            result = fvm_value_string_bytes(&url, reference, app + 1U + name);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    const bool notify_close = stream->rtmp && connection->rtmp_open && !connection->rtmp_session;
    fvm_net::close(*stream);
    if (notify_close)
    {
        const unsigned long retired = stream->generation;
        result = fvm_net::status(context, stream->connection, "NetConnection.Connect.Closed", false);
        if (result != FVM_OK || stream->generation != retired || connection->generation != generation ||
            other_rtmp_stream(context, stream))
        {
            return result;
        }
        if (!fvm_net::rtmp_allowed(context, connection->storage->properties.find("uri")->second))
        {
            return fvm_net::status(context, self, "NetStream.Play.Failed", true);
        }
    }
    stream->version = version;
    stream->report_at = fvm_net::clock() + FVM_NET_BUFFER_REPORT_MS;
    if (rtmp && connection->rtmp_session)
    {
        const bool live = count > 1 && args[1].type == FVM_VALUE_NUMBER && args[1].number == -1;
        result = fvm_net::open_rtmp_play(context, *stream, *connection, url,
            live ? FVM_AVM1_RTMP_PLAY_LIVE : FVM_AVM1_RTMP_PLAY);
        return result == FVM_OK || result == FVM_OUT_OF_MEMORY ? result :
            fvm_net::status(context, self, "NetStream.Play.StreamNotFound", true);
    }
    stream->rtmp = rtmp;
    FVM_Value accepted;
    unsigned int flags = rtmp ? FVM_AVM1_DATA_RTMP_MEDIA : 0U;
    if (!rtmp)
    {
        stream->request_origin = fvm_connections::origin(context);
        stream->requested_policy = stream->check_policy;
        if (stream->requested_policy)
        {
            flags = FVM_AVM1_DATA_MEDIA_POLICY;
        }
    }
    result = fvm_data::request(context, self, url, &accepted, 0, flags);
    if (result != FVM_OK)
    {
        fvm_net::close(*stream);
        return result;
    }
    return accepted.boolean ? FVM_OK : fvm_net::received(context, self, 0, 0, FVM_AVM1_DATA_FAILED);
}


/* [GC:] EN: Stop self on context; when discard is true also remove all current
 * Video surfaces before notifying the connection. Roots protect both receivers
 * during callbacks. RU: Остановить self в context; при discard удалить текущие
 * кадры Video до уведомления соединения. Корни удерживают обоих получателей. */
FVM_Result stop_stream(FVM_Context *context, FVM_Object *self, bool discard)
{
    FVM_NetStreamState *stream = fvm_net::state(context, self);
    if (!stream)
    {
        return FVM_OK;
    }
    FVM_Object *owner = stream->connection;
    FVM_ObjectRootScope stream_root(context, self);
    FVM_ObjectRootScope connection_root(context, owner);
    const fvm_net::Connection *connection = stream->rtmp ? fvm_net::connection(context, owner) : 0;
    const bool notify = connection && connection->rtmp_open && !connection->rtmp_session;
    fvm_net::close(*stream);
    if (discard)
    {
        const fvm_detail::vector<unsigned char> empty;
        const FVM_Result cleared = fvm_net::present_live(context, self, stream->targets, 0, 0, empty);
        if (cleared != FVM_OK)
        {
            return cleared;
        }
    }
    return notify ? fvm_net::status(context, owner, "NetConnection.Connect.Closed", false) : FVM_OK;
}


/* [GC:] EN: Stop playback without clearing existing ordinary Video surfaces.
 * RU: Остановить воспроизведение без очистки обычных поверхностей Video. */
FVM_Result close_stream(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *, void *)
{
    return stop_stream(context, self, false);
}


/* [GC:] EN: Set or toggle the user pause while preserving current media time.
 * RU: Установить или переключить паузу с сохранением времени видео. */
FVM_Result pause(FVM_Context *context, FVM_Object *self, unsigned count, const FVM_Value *args, FVM_Value *, void *)
{
    FVM_NetStreamState *stream = fvm_net::state(context, self);
    if (!stream)
    {
        return FVM_OK;
    }
    bool enabled = !stream->paused;
    if (count && args[0].type != FVM_VALUE_UNDEFINED)
    {
        FVM_Value value;
        const FVM_Result result = fvm_exec_to_boolean(context, args, &value);
        if (result != FVM_OK)
        {
            return result;
        }
        enabled = value.boolean != 0;
    }
    if (stream->paused != enabled)
    {
        if (enabled)
        {
            const FVM_Result stopped = stream->media.audio.stop(context, self);
            if (stopped != FVM_OK)
            {
                return stopped;
            }
        }
        stream->media.audio.seek(stream->time, stream->media.origin);
        stream->paused = enabled;
        stream->sampled = fvm_net::clock();
        if (!enabled && stream->ticking)
        {
            stream->report_at = stream->sampled;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Prepare to seek from the preceding keyframe, including while paused.
 * RU: Подготовить перемотку от предыдущего ключевого кадра, в том числе на паузе. */
FVM_Result seek(FVM_Context *context, FVM_Object *self, unsigned count, const FVM_Value *args, FVM_Value *, void *)
{
    FVM_NetStreamState *stream = fvm_net::state(context, self);
    if (!stream || !count || !stream->media.ready())
    {
        return FVM_OK;
    }
    FVM_Value seconds;
    const FVM_Result result = fvm_exec_to_number(context, 0, args, &seconds);
    if (result != FVM_OK)
    {
        return result;
    }
    const double target = seconds.number * FVM_FLV_TIME_SCALE;
    const double end = stream->media.end_time();
    if (!stream->media.ready() || !(target >= 0.0 && target <= end))
    {
        const FVM_Value last = number(end / FVM_FLV_TIME_SCALE);
        return fvm_net::status(context, self, "NetStream.Seek.InvalidTime", true, &last);
    }
    const FVM_Result stopped = stream->media.audio.stop(context, self);
    if (stopped != FVM_OK)
    {
        return stopped;
    }
    stream->seek_time = target;
    stream->ticking = true;
    stream->seeking = true;
    stream->seek_pending = true;
    stream->ending = false;
    return FVM_OK;
}


/* [GC:] EN: Expose the committed playback position in seconds.
 * RU: Вернуть подтверждённое время воспроизведения в секундах. */
FVM_Result time(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *out, void *)
{
    const FVM_NetStreamState *stream = fvm_net::state(context, self);
    if (stream)
    {
        fvm_value_number(out, stream->time / FVM_FLV_TIME_SCALE);
    }
    return FVM_OK;
}


/* [GC:] EN: Expose counted progress or final source size, starting at zero.
 * RU: Вернуть число принятых байтов или размер источника, начиная с нуля. */
template <bool total>
FVM_Result size(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *out, void *)
{
    const FVM_NetStreamState *stream = fvm_net::state(context, self);
    if (stream)
    {
        FVM_Object *data = fvm_data::state(context, self);
        const FVM_Value &value = data->properties.find(total ? "total" : "received")->second;
        fvm_value_number(out, value.type == FVM_VALUE_NUMBER ? value.number : 0.0);
    }
    return FVM_OK;
}


/* [GC:] EN: Expose available buffered video duration after the current timestamp.
 * RU: Вернуть длительность буферизованного видео после текущего времени. */
FVM_Result buffered(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *out, void *)
{
    const FVM_NetStreamState *stream = fvm_net::state(context, self);
    if (stream)
    {
        const double seconds = stream->seeking ? 0 :
            (stream->media.end_time(stream->source_complete) - stream->time) / FVM_FLV_TIME_SCALE;
        fvm_value_number(out, seconds > 0 ? seconds : 0);
    }
    return FVM_OK;
}

/* [GC:] EN: Change the desired buffered delay after converting the first argument.
 * RU: Изменить требуемую задержку буфера после преобразования первого аргумента. */
FVM_Result set_buffer_time(FVM_Context *context, FVM_Object *self, unsigned count, const FVM_Value *args,
    FVM_Value *, void *)
{
    FVM_NetStreamState *stream = fvm_net::state(context, self);
    if (!stream || !count)
    {
        return FVM_OK;
    }
    FVM_Value seconds;
    const FVM_Result result = fvm_exec_to_number(context, 0, args, &seconds);
    if (result == FVM_OK && seconds.number >= 0 &&
        seconds.number <= std::numeric_limits<double>::max() / FVM_FLV_TIME_SCALE)
    {
        stream->buffer_ms = seconds.number * FVM_FLV_TIME_SCALE;
        if (stream->buffering != FVM_NET_BUFFER_READY)
        {
            stream->sampled = fvm_net::clock();
        }
    }
    return result;
}


/* [GC:] EN: Return the desired buffered delay in seconds.
 * RU: Вернуть требуемую задержку буфера в секундах. */
FVM_Result buffer_time(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *out, void *)
{
    const FVM_NetStreamState *stream = fvm_net::state(context, self);
    if (stream)
    {
        fvm_value_number(out, stream->buffer_ms / FVM_FLV_TIME_SCALE);
    }
    return FVM_OK;
}
}

namespace fvm_net
{

/* EN: Stable stream callbacks, methods followed by measured properties.
 * RU: Стабильные привязки методов и измеряемых свойств потока. */
const fvm_connections::Binding stream_bindings[] = {
    {FVM_NET_STREAM_CALLBACK_ID, 0, construct},
    {FVM_NET_STREAM_CALLBACK_ID + 1, "play", play},
    {FVM_NET_STREAM_CALLBACK_ID + 2, "close", close_stream},
    {FVM_NET_STREAM_CALLBACK_ID + 3, "pause", pause},
    {FVM_NET_STREAM_CALLBACK_ID + 4, "seek", seek},
    {FVM_NET_STREAM_CALLBACK_ID + 10, "setBufferTime", set_buffer_time},
    {FVM_NET_STREAM_CALLBACK_ID + 12, "publish", publish},
    {FVM_NET_STREAM_CALLBACK_ID + 13, "attachVideo", publish_camera},
    {FVM_NET_STREAM_CALLBACK_ID + 14, "send", publish_data},
    {FVM_NET_STREAM_CALLBACK_ID + 15, "attachAudio", publish_audio},
    {FVM_NET_STREAM_CALLBACK_ID + 5, "time", time},
    {FVM_NET_STREAM_CALLBACK_ID + 6, "bytesLoaded", size<false>},
    {FVM_NET_STREAM_CALLBACK_ID + 7, "bytesTotal", size<true>},
    {FVM_NET_STREAM_CALLBACK_ID + 8, "bufferLength", buffered},
    {FVM_NET_STREAM_CALLBACK_ID + 11, "bufferTime", buffer_time},
    {FVM_NET_STREAM_CALLBACK_ID + 9, "attachVideo", attach},
    {0, 0, 0}};


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_NetStreamState *state(FVM_Context *context, FVM_Object *object)
{
    return object && object->owner == context && object->resource_kind == FVM_RESOURCE_NET_STREAM &&
        object->release_resource == release ? static_cast<FVM_NetStreamState *>(object->resource) : 0;
}
}



/* [GC:] EN/RU: See flashvm/avm2_net_stream.h. / См. flashvm/avm2_net_stream.h. */
extern "C" FVM_Result fvm_avm2_net_stream_dispose(FVM_Context *context, FVM_Object *stream)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        !fvm_net::state(context, stream))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        return stop_stream(context, stream, true);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}

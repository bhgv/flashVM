/* Copyright (c) 2026 bhgv
 * EN: Decode stream packets and dispatch playback events on the VM owner.
 * RU: Декодирование сетевых пакетов и доставка событий у владельца VM.
 */
#include "net_stream.hpp"
#include "net_remoting.hpp"
#include "rtmp_session.hpp"
#include "../data/data_internal.hpp"
#include "../movieclip_storage.hpp"
#include "../shared/sol.hpp"
#include "../../core/optional_method.hpp"
#include "monotonic_port.h"
#include <cstring>


/* [GC:] EN: Prepare native state for a live graph object and its traced references.
 * RU: Подготовить нативное состояние объекта графа с отслеживаемыми ссылками. */
FVM_NetStreamState::FVM_NetStreamState(FVM_Object *owner, FVM_Object *source, FVM_Object *clips)
    : request_origin(), check_policy(false), requested_policy(false), granted_policy(false),
      sent_width(0), sent_frames(0), paced_bandwidth(0), video_due(0), live_only(false),
      next(0), object(owner), connection(source), targets(clips), time(0), generation(0), rtmp_play(0), rtmp_published_at(0),
      rtmp_audio_at(0),
      buffer_ms(FVM_NET_INITIAL_BUFFER_MS), sampled(0), report_at(0), seek_time(0), receive_fps(0),
      last_picture(-1), picture_interval(0), version(0),
      buffer_notices(0), ticking(false), paused(false), rtmp(false), rtmp_publishing(false), rtmp_published(false),
      source_complete(false),
      buffering(FVM_NET_BUFFER_INITIAL), metadata_sent(false), seeking(false), seek_pending(false),
      seek_buffer(FVM_NET_SEEK_BUFFER_NONE), buffer_reported_full(false), buffer_was_flushing(false), ending(false),
      receive_audio(true), receive_video(true), pending_picture(false)
{
}

namespace fvm_net
{
using namespace fvm_movieclip_storage;

namespace
{


/* [GC:] EN: Reset a failed media receiver and report a terminal event on the
 * associated RTMP connection, if any. A handler can replace the source.
 * RU: Сбросить ошибочный поток и сообщить о завершении связанного RTMP.
 * Обработчик может заменить источник. */
FVM_Result failed(FVM_Context *context, FVM_NetStreamState &stream, const char *code, size_t count = 0)
{
    FVM_Object *owner = stream.connection;
    const Connection *remote = stream.rtmp ? connection(context, owner) : 0;
    const bool opened = remote && remote->rtmp_open;
    const bool notify = remote && remote->rtmp && !remote->rtmp_session;
    close(stream);
    FVM_Object *data = fvm_data::state(context, stream.object);
    data->properties.find("received")->second = number(static_cast<double>(count));
    const unsigned long generation = stream.generation;
    const FVM_Result result = notify ? status(context, owner, opened ? "NetConnection.Connect.Closed" :
        "NetConnection.Connect.Failed", !opened) : FVM_OK;
    return result == FVM_OK && generation == stream.generation ? status(context, stream.object, code, true) : result;
}


/* [GC:] EN: Close a confirmed RTMP transfer after successful EOF, retaining the buffered media.
 * RU: Закрыть подтверждённую передачу RTMP после EOF, сохранив буферизованные кадры. */
FVM_Result rtmp_eof(FVM_Context *context, FVM_NetStreamState &stream, Connection &remote)
{
    stream.rtmp = false;
    remote.rtmp_open = false;
    return status(context, stream.connection, "NetConnection.Connect.Closed", false);
}


/* EN: Check whether buffered media up to last can advance the stream.
 * RU: Проверить, достаточно ли данных до last для продвижения потока. */
bool playable_lead(const FVM_NetStreamState &stream, double last)
{
    const double remaining = last - stream.time;
    return stream.source_complete || (remaining > 0 && remaining >= stream.buffer_ms);
}


/* [GC:] EN: Resume the playhead when the stream has enough media before last
 * (milliseconds). Use now to discard elapsed wait time and deliver pending metadata on context.
 * RU: Возобновить воспроизведение, когда до last (миллисекунды) достаточно данных.
 * Учесть now, чтобы пропустить время ожидания, и передать метаданные в context. */
FVM_Result refill(FVM_Context *context, FVM_NetStreamState &stream, double now, double last)
{
    if (stream.buffering == FVM_NET_BUFFER_READY)
    {
        return send_metadata(context, stream);
    }
    if (now >= stream.sampled)
    {
        stream.sampled = now;
    }
    if (!playable_lead(stream, last))
    {
        return FVM_OK;
    }
    const double remaining = last - stream.time;
    stream.buffering = FVM_NET_BUFFER_READY;
    if (remaining > 0 && remaining >= stream.buffer_ms)
    {
        stream.buffer_notices |= FVM_NET_NOTIFY_BUFFER_FULL;
    }
    return send_metadata(context, stream);
}


/* EN: Check whether a callback changed the source generation or queued another seek.
 * RU: Проверить, заменил ли обработчик источник generation либо запросил новую перемотку. */
bool playback_changed(const FVM_NetStreamState &stream, unsigned long generation)
{
    return generation != stream.generation || stream.seek_pending;
}


/* [GC:] EN: Report and apply a queued seek on context's owner at now. A handler
 * can replace the seek or the whole stream before the decoder is reset.
 * RU: Передать событие и выполнить перемотку в потоке context в момент now.
 * Обработчик может заменить позицию или весь поток до сброса декодера. */
FVM_Result apply_seek(FVM_Context *context, FVM_NetStreamState &stream, double now)
{
    const unsigned long generation = stream.generation;
    stream.seek_pending = false;
    if (stream.version >= FVM_NET_FILE_STATUS_VERSION)
    {
        const FVM_Result result = status(context, stream.object, "NetStream.Seek.Notify", false);
        if (result != FVM_OK || playback_changed(stream, generation))
        {
            return result;
        }
    }
    const bool rewind = stream.seek_time == 0;
    reset_metadata(stream, !rewind || stream.version < FVM_NET_FILE_STATUS_VERSION);
    if (rewind)
    {
        stream.buffer_reported_full = false;
    }
    stream.time = stream.media.seek(stream.seek_time);
    stream.sampled = now;
    const bool rebuild = !rewind && stream.paused && (stream.buffering == FVM_NET_BUFFER_READY ||
        stream.seek_buffer == FVM_NET_SEEK_BUFFER_RESUMING);
    stream.seek_buffer = rebuild ? FVM_NET_SEEK_BUFFER_RESUMING : FVM_NET_SEEK_BUFFER_NONE;
    stream.buffering = FVM_NET_BUFFER_INITIAL;
    stream.buffer_notices = 0;
    stream.buffer_was_flushing = false;
    return stream.paused && playable_lead(stream, stream.media.end_time(stream.source_complete)) ?
        send_metadata(context, stream) : FVM_OK;
}


/* [GC:] EN: Dispatch due buffer reports on context using now and the last
 * media timestamp. Consumption is independent of the report interval.
 * RU: Передать очередные события буфера в context по now и последнему времени
 * кадров last. Воспроизведение не зависит от интервала уведомлений. */
FVM_Result report_buffer(FVM_Context *context, FVM_NetStreamState &stream, double now, double last)
{
    if (now < stream.report_at)
    {
        return FVM_OK;
    }
    stream.report_at = now + FVM_NET_BUFFER_REPORT_MS;
    const unsigned long generation = stream.generation;
    const bool ended = stream.ending;
    const bool starved = (stream.buffer_notices & FVM_NET_NOTIFY_BUFFER_EMPTY) != 0;
    const bool rebuild = stream.seek_buffer == FVM_NET_SEEK_BUFFER_REBUILT &&
        stream.buffering == FVM_NET_BUFFER_READY && !starved && !ended;
    const unsigned int notices = stream.buffer_notices | (rebuild ?
        FVM_NET_NOTIFY_BUFFER_EMPTY | FVM_NET_NOTIFY_BUFFER_FULL : 0U);
    const bool full = (notices & FVM_NET_NOTIFY_BUFFER_FULL) != 0;
    const bool empty = (notices & FVM_NET_NOTIFY_BUFFER_EMPTY) != 0;
    const bool initial_short = ended && !full && !stream.buffer_reported_full;
    const bool eof_reports = stream.version >= FVM_NET_FILE_STATUS_VERSION && stream.source_complete;
    const bool resume_after_seek = stream.seek_buffer == FVM_NET_SEEK_BUFFER_RESUMING && full && !ended;
    const bool flush = eof_reports && (ended ? initial_short || stream.buffer_was_flushing :
        stream.buffer_reported_full && stream.buffering == FVM_NET_BUFFER_READY && !resume_after_seek);
    stream.buffer_notices = 0;
    stream.ending = false;
    if (resume_after_seek)
    {
        stream.seek_buffer = FVM_NET_SEEK_BUFFER_REBUILT;
    }
    else if (rebuild || ended || (starved && stream.seek_buffer == FVM_NET_SEEK_BUFFER_REBUILT))
    {
        stream.seek_buffer = FVM_NET_SEEK_BUFFER_NONE;
    }
    if (flush && !ended)
    {
        stream.buffer_was_flushing = last - stream.time >= stream.buffer_ms;
    }
    const bool empty_first = empty && full && !ended && stream.buffering == FVM_NET_BUFFER_READY;
    if (empty_first)
    {
        const FVM_Result result = status(context, stream.object, "NetStream.Buffer.Empty", false);
        if (result != FVM_OK || playback_changed(stream, generation))
        {
            return result;
        }
    }
    if (full)
    {
        stream.buffer_reported_full = true;
        const FVM_Result result = status(context, stream.object, "NetStream.Buffer.Full", false);
        if (result != FVM_OK || playback_changed(stream, generation))
        {
            return result;
        }
    }
    if (empty && !empty_first && !(initial_short && eof_reports))
    {
        const FVM_Result result = status(context, stream.object, "NetStream.Buffer.Empty", false);
        if (result != FVM_OK || playback_changed(stream, generation))
        {
            return result;
        }
    }
    return flush ? status(context, stream.object, "NetStream.Buffer.Flush", false) : FVM_OK;
}
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
void close(FVM_NetStreamState &stream)
{
    FVM_Object *data = fvm_data::state(stream.object->owner, stream.object);
    if (data)
    {
        fvm_value_number(&data->properties.find("serial")->second, 0);
        fvm_value_number(&data->properties.find("received")->second, 0);
        fvm_value_undefined(&data->properties.find("total")->second);
    }
    if (stream.rtmp)
    {
        Connection *remote = connection(stream.object->owner, stream.connection);
        if (stream.rtmp_play)
        {
            close_rtmp_play(stream);
        }
        else if (remote)
        {
            remote->rtmp_open = false;
        }
        stream.rtmp = false;
    }
    stream.media.audio.stop(stream.object->owner, stream.object);
    ++stream.generation;
    stream.response_location = fvm_detail::string();
    stream.requested_policy = stream.granted_policy = false;
    stream.ticking = stream.paused = stream.source_complete = stream.seeking = stream.seek_pending = false;
    stream.seek_buffer = FVM_NET_SEEK_BUFFER_NONE;
    stream.buffer_reported_full = stream.buffer_was_flushing = stream.ending = false;
    stream.buffering = FVM_NET_BUFFER_INITIAL;
    stream.buffer_notices = 0;
    reset_metadata(stream, false);
    stream.time = stream.sampled = stream.report_at = stream.seek_time = 0;
    stream.last_picture = -1;
    stream.picture_interval = 0;
    stream.pending_picture = false;
    stream.media.reset();
    fvm_stage_video_clear_stream(stream.object->owner, stream.object);
}


/* EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
double clock()
{
    double now = 0;
    fvm_port_monotonic_ms(&now);
    return now;
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result received(FVM_Context *context, FVM_Object *target, const void *bytes, size_t count, unsigned int phase,
    bool stream_eof)
{
    FVM_NetStreamState *stream = state(context, target);
    if (!stream)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Connection *remote = stream->rtmp ? connection(context, stream->connection) : 0;
    if (phase == FVM_AVM1_DATA_FAILED || !(connected(context, stream->connection) || (remote && remote->rtmp)))
    {
        return failed(context, *stream, "NetStream.Play.StreamNotFound", count);
    }
    const bool final = phase == FVM_AVM1_DATA_COMPLETE;
    const bool started = stream->media.ready();
    const size_t prefix = final && !stream_eof ? stream->media.bytes.size() : 0;
    const unsigned char *input = static_cast<const unsigned char *>(bytes);
    FVM_Result result = FVM_INVALID_ARGUMENT;
    if (prefix <= count && (!prefix || std::memcmp(stream->media.bytes.begin(), input, prefix) == 0))
    {
        result = stream->media.append(context, prefix ? input + prefix : input, count - prefix, final);
    }
    if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
    {
        return failed(context, *stream, "NetStream.Play.Failed");
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *data = fvm_data::state(context, target);
    data->properties.find("received")->second = number(static_cast<double>(stream->media.bytes.size()));
    if (final)
    {
        stream->source_complete = true;
        data->properties.find("total")->second = number(static_cast<double>(stream->media.bytes.size()));
    }
    if (stream->buffering != FVM_NET_BUFFER_READY)
    {
        stream->sampled = clock();
    }
    if (!started && stream->media.ready())
    {
        stream->media.origin = stream->media.first_time();
        stream->ticking = true;
        stream->seeking = true;
        const unsigned long generation = stream->generation;
        if (remote && !remote->rtmp_open)
        {
            remote->rtmp_open = true;
            result = status(context, stream->connection, "NetConnection.Connect.Success", false);
            if (result != FVM_OK || generation != stream->generation)
            {
                return result;
            }
        }
        result = status(context, target, "NetStream.Play.Start", false);
        if (result != FVM_OK || generation != stream->generation)
        {
            return result;
        }
    }
    const unsigned long generation = stream->generation;
    if (stream_eof)
    {
        stream->rtmp_play = 0;
        stream->rtmp = false;
    }
    else if (final && remote)
    {
        result = rtmp_eof(context, *stream, *remote);
        if (result != FVM_OK || generation != stream->generation)
        {
            return result;
        }
    }
    if (stream->paused && stream->media.codec == FVM_FLV_AVC_CODEC && stream->media.pixels.empty() &&
        !stream->media.frames.empty())
    {
        stream->seeking = true;
    }
    if (stream->paused && stream->ticking && !stream->seek_pending &&
        playable_lead(*stream, stream->media.end_time(stream->source_complete)))
    {
        return send_metadata(context, *stream);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result poll(FVM_Context *context, int &pending)
{
    double now = 0;
    for (FVM_NetStreamState *stream = context->net_streams; stream; stream = stream->next)
    {
        if (!stream->seeking && !stream->ending && (!stream->ticking || stream->paused))
        {
            continue;
        }
        if (!now)
        {
            now = clock();
        }
        const unsigned long generation = stream->generation;
        const double last = stream->media.end_time(stream->source_complete);
        FVM_Result result = FVM_OK;
        if (stream->ending)
        {
            result = report_buffer(context, *stream, now, last);
            if (result != FVM_OK)
            {
                return result;
            }
            if (stream->ending || stream->seeking || stream->ticking)
            {
                pending = 1;
            }
            continue;
        }
        if (stream->seek_pending)
        {
            result = apply_seek(context, *stream, now);
            if (result != FVM_OK)
            {
                return result;
            }
            if (playback_changed(*stream, generation))
            {
                pending = 1;
                continue;
            }
        }
        if (stream->seeking || !stream->paused)
        {
            result = stream->seeking ? send_metadata(context, *stream, true) :
                refill(context, *stream, now, last);
            if (result != FVM_OK)
            {
                return result;
            }
            if (playback_changed(*stream, generation))
            {
                pending = 1;
                continue;
            }
        }
        const bool seeking = stream->seeking;
        if (!seeking && !can_present(*stream))
        {
            stream->sampled = now;
            continue;
        }
        if (!stream->paused && !seeking && stream->buffering == FVM_NET_BUFFER_READY &&
            now > stream->sampled && last > stream->time)
        {
            const double advance = stream->time + (now - stream->sampled);
            stream->time = advance < last ? advance : last;
        }
        if (now >= stream->sampled)
        {
            stream->sampled = now;
        }
        bool changed = false;
        result = stream->media.advance(context, stream->time, changed);
        if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
        {
            result = failed(context, *stream, "NetStream.Play.Failed");
        }
        else if (result == FVM_OK)
        {
            const bool complete = stream->media.playback_complete();
            const bool mixed = !stream->media.frames.empty() && stream->media.audio.has_samples();
            if (stream->media.caught_up(stream->time))
            {
                stream->seeking = false;
            }
            result = present_received(*stream, now, changed, seeking || (complete && stream->source_complete));
            const bool draining_buffer = mixed && stream->buffering == FVM_NET_BUFFER_STARVED;
            if (result == FVM_OK && stream->receive_audio && !stream->paused &&
                (stream->buffering == FVM_NET_BUFFER_READY || draining_buffer))
            {
                const double audio_end = draining_buffer && stream->time < last ? stream->time : last;
                result = stream->media.audio.play(context, stream->object, stream->time,
                    stream->media.origin, stream->source_complete, mixed ? audio_end : -1);
            }
            if (result == FVM_OK && (complete || !stream->source_complete) &&
                !stream->paused && stream->buffering == FVM_NET_BUFFER_READY &&
                stream->time >= last)
            {
                if (stream->source_complete && !stream->pending_picture &&
                    (!stream->receive_audio || stream->media.audio.finished(mixed)))
                {
                    stream->ticking = false;
                    stream->ending = true;
                    stream->buffer_notices |= FVM_NET_NOTIFY_BUFFER_EMPTY;
                    result = status(context, stream->object, "NetStream.Play.Stop", false);
                }
                else if (!stream->source_complete)
                {
                    stream->buffering = FVM_NET_BUFFER_STARVED;
                    stream->buffer_notices |= FVM_NET_NOTIFY_BUFFER_EMPTY;
                }
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (!playback_changed(*stream, generation) && !stream->paused)
        {
            result = report_buffer(context, *stream, now, last);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (stream->ending || stream->seeking || (stream->ticking && !stream->paused))
        {
            pending = 1;
        }
    }
    return FVM_OK;
}
}

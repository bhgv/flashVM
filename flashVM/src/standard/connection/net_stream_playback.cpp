/* Copyright (c) 2026 bhgv
 * EN: Decode stream packets and dispatch playback events on the VM owner.
 * RU: Декодирование сетевых пакетов и доставка событий у владельца VM.
 */
#include "net_stream.hpp"
#include "net_remoting.hpp"
#include "../data/data_internal.hpp"
#include "../movieclip_storage.hpp"
#include "../shared/sol.hpp"
#include "../../core/optional_method.hpp"
#include "monotonic_port.h"
#include <cstring>


/* [GC:] EN: Prepare native state for a live graph object and its traced references.
 * RU: Подготовить нативное состояние объекта графа с отслеживаемыми ссылками. */
FVM_NetStreamState::FVM_NetStreamState(FVM_Object *owner, FVM_Object *source, FVM_Object *clips)
    : next(0), object(owner), connection(source), targets(clips), time(0), generation(0),
      buffer_ms(FVM_NET_INITIAL_BUFFER_MS), sampled(0), ticking(false), paused(false), source_complete(false),
      waiting_for_buffer(true), empty_notified(false), metadata_sent(false), seeking(false)
{
}

namespace fvm_net
{
using namespace fvm_movieclip_storage;

namespace
{


/* [GC:] EN: Decode the indexed metadata payload once, then call this stream's
 * handler on context. Unsupported auxiliary data leaves playback available.
 * RU: Прочитать метаданные один раз и вызвать обработчик потока. Неподдерживаемые
 * вспомогательные данные не мешают воспроизведению. */
FVM_Result send_metadata(FVM_Context *context, FVM_NetStreamState &stream)
{
    if (stream.metadata_sent || !stream.media.metadata_size)
    {
        return FVM_OK;
    }
    const FVM_FLVPlayback &media = stream.media;
    const Connection *source = connection(context, stream.connection);
    FVM_Value metadata;
    const FVM_Result read = fvm_sol::read_value(context, source ? source->storage : 0,
        media.bytes.begin() + media.metadata_offset, media.metadata_size, &metadata);
    if (read == FVM_OUT_OF_MEMORY)
    {
        return read;
    }
    stream.metadata_sent = true;
    if (read != FVM_OK)
    {
        return FVM_OK;
    }
    return fvm_object_call_optional_args(context, stream.object, "onMetaData", 1, &metadata);
}


/* EN: Check whether enough source time has arrived to resume the playhead.
 * RU: Проверить, достаточно ли полученных данных для продолжения шкалы. */
bool buffer_full(const FVM_NetStreamState &stream, double last)
{
    const double remaining = last - stream.time;
    return stream.source_complete || (remaining > 0 && remaining >= stream.buffer_ms);
}


/* [GC:] EN: Deliver a buffer transition after its state is committed.
 * RU: Передать переход состояния буфера после его записи. */
FVM_Result buffer_status(FVM_Context *context, FVM_NetStreamState &stream, double last)
{
    if (!stream.waiting_for_buffer)
    {
        return FVM_OK;
    }
    if (buffer_full(stream, last))
    {
        stream.waiting_for_buffer = stream.empty_notified = false;
        return status(context, stream.object, "NetStream.Buffer.Full", false);
    }
    if (stream.empty_notified)
    {
        return FVM_OK;
    }
    stream.empty_notified = true;
    return status(context, stream.object, "NetStream.Buffer.Empty", false);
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
    stream.media.audio.stop(stream.object->owner, stream.object);
    ++stream.generation;
    stream.ticking = stream.paused = stream.source_complete = stream.seeking = false;
    stream.waiting_for_buffer = true;
    stream.empty_notified = stream.metadata_sent = false;
    stream.time = stream.sampled = 0;
    stream.media.reset();
}


/* EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
double clock()
{
    double now = 0;
    fvm_port_monotonic_ms(&now);
    return now;
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result received(FVM_Context *context, FVM_Object *target, const void *bytes, size_t count, unsigned int phase)
{
    FVM_NetStreamState *stream = state(context, target);
    if (!stream)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (phase == FVM_AVM1_DATA_FAILED || !connected(context, stream->connection))
    {
        close(*stream);
        FVM_Object *data = fvm_data::state(context, target);
        data->properties.find("received")->second = number(static_cast<double>(count));
        return status(context, target, "NetStream.Play.StreamNotFound", true);
    }
    const bool final = phase == FVM_AVM1_DATA_COMPLETE;
    const bool started = stream->media.ready();
    const size_t prefix = final ? stream->media.bytes.size() : 0;
    const unsigned char *input = static_cast<const unsigned char *>(bytes);
    FVM_Result result = FVM_INVALID_ARGUMENT;
    if (prefix <= count && (!prefix || std::memcmp(stream->media.bytes.begin(), input, prefix) == 0))
    {
        result = stream->media.append(context, prefix ? input + prefix : input, count - prefix, final);
    }
    if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
    {
        close(*stream);
        return status(context, target, "NetStream.Play.Failed", true);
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
        data->properties.find("total")->second = number(static_cast<double>(count));
    }
    if (stream->waiting_for_buffer)
    {
        stream->sampled = clock();
    }
    if (!started && stream->media.ready())
    {
        stream->media.origin = stream->media.first_time();
        stream->ticking = true;
        stream->seeking = true;
        const unsigned long generation = stream->generation;
        result = status(context, target, "NetStream.Play.Start", false);
        if (result != FVM_OK || generation != stream->generation)
        {
            return result;
        }
    }
    const unsigned long generation = stream->generation;
    result = send_metadata(context, *stream);
    return result == FVM_OK && final && generation == stream->generation ?
        status(context, target, "NetStream.Buffer.Flush", false) : result;
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result poll(FVM_Context *context, int &pending)
{
    double now = 0;
    for (FVM_NetStreamState *stream = context->net_streams; stream; stream = stream->next)
    {
        if (!stream->seeking && (!stream->ticking || stream->paused))
        {
            continue;
        }
        if (!now)
        {
            now = clock();
        }
        const unsigned long generation = stream->generation;
        const double last = stream->media.end_time();
        FVM_Result result = FVM_OK;
        if (!stream->paused && !stream->seeking)
        {
            if (stream->waiting_for_buffer && now >= stream->sampled)
            {
                stream->sampled = now; /* A newly full buffer starts from the held playhead. */
            }
            result = buffer_status(context, *stream, last);
            if (result != FVM_OK)
            {
                return result;
            }
            if (generation != stream->generation || stream->seeking)
            {
                pending = 1;
                continue;
            }
        }
        if (!stream->paused && !stream->seeking && !stream->waiting_for_buffer && now > stream->sampled)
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
            close(*stream);
            result = status(context, stream->object, "NetStream.Play.Failed", true);
        }
        else if (result == FVM_OK)
        {
            const bool complete = stream->media.next == stream->media.frames.size();
            if (complete || stream->media.frames[stream->media.next].time > stream->media.origin + stream->time)
            {
                stream->seeking = false;
            }
            if (changed)
            {
                result = present(context, *stream);
            }
            if (result == FVM_OK && !stream->paused && !stream->waiting_for_buffer)
            {
                result = stream->media.audio.play(context, stream->object, stream->time,
                    stream->media.origin, stream->source_complete);
            }
            if (result == FVM_OK && complete && !stream->paused && stream->time >= last)
            {
                if (stream->source_complete && stream->media.audio.finished())
                {
                    stream->ticking = false;
                    result = status(context, stream->object, "NetStream.Play.Stop", false);
                }
                else if (!stream->source_complete)
                {
                    stream->waiting_for_buffer = true;
                    result = buffer_status(context, *stream, last);
                }
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (stream->seeking || (stream->ticking && !stream->paused))
        {
            pending = 1;
        }
    }
    return FVM_OK;
}
}

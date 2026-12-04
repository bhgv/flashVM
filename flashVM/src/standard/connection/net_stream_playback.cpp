/* Copyright (c) 2026 bhgv
 * EN: Decode stream packets and dispatch playback events on the VM owner.
 * RU: Декодирование сетевых пакетов и доставка событий у владельца VM.
 */
#include "net_stream.hpp"
#include "../data/data_internal.hpp"
#include "../movieclip_storage.hpp"
#include "monotonic_port.h"
#include <cstring>


/* [GC:] EN: Prepare native state for a live graph object and its traced references.
 * RU: Подготовить нативное состояние объекта графа с отслеживаемыми ссылками. */
FVM_NetStreamState::FVM_NetStreamState(FVM_Object *owner, FVM_Object *source, FVM_Object *clips)
    : next(0), object(owner), connection(source), targets(clips), time(0), sampled(0), ticking(false),
      paused(false), source_complete(false), seeking(false)
{
}

namespace fvm_net
{
using namespace fvm_movieclip_storage;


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
    stream.ticking = stream.paused = stream.source_complete = stream.seeking = false;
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
    const bool started = !stream->media.frames.empty();
    const size_t prefix = final ? stream->media.bytes.size() : 0;
    const unsigned char *input = static_cast<const unsigned char *>(bytes);
    FVM_Result result = FVM_INVALID_ARGUMENT;
    if (prefix <= count && (!prefix || std::memcmp(stream->media.bytes.begin(), input, prefix) == 0))
    {
        const bool waiting = started && stream->media.next == stream->media.frames.size() &&
            stream->time >= stream->media.frames.back().time;
        result = stream->media.append(context, prefix ? input + prefix : input, count - prefix, final);
        if (result == FVM_OK && waiting)
        {
            stream->sampled = clock();
        }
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
    if (!started && !stream->media.frames.empty())
    {
        stream->sampled = clock();
        stream->ticking = true;
        stream->seeking = true;
        return status(context, target, "NetStream.Play.Start", false);
    }
    return FVM_OK;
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
        const double last = static_cast<double>(stream->media.frames.back().time);
        if (!stream->paused && !stream->seeking && now > stream->sampled)
        {
            const double advance = stream->time + (now - stream->sampled);
            stream->time = advance < last ? advance : last;
        }
        if (now >= stream->sampled)
        {
            stream->sampled = now;
        }
        bool changed = false;
        FVM_Result result = stream->media.advance(context, stream->time, changed);
        if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
        {
            close(*stream);
            result = status(context, stream->object, "NetStream.Play.Failed", true);
        }
        else if (result == FVM_OK)
        {
            const bool complete = stream->media.next == stream->media.frames.size();
            if (complete || stream->media.frames[stream->media.next].time > stream->time)
            {
                stream->seeking = false;
            }
            if (changed)
            {
                result = present(context, *stream);
            }
            if (result == FVM_OK && complete && stream->source_complete && !stream->paused)
            {
                stream->ticking = false;
                result = status(context, stream->object, "NetStream.Play.Stop", false);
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

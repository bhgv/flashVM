/* Copyright (c) 2026 bhgv
 * EN: Decode stream packets and dispatch playback events on the VM owner.
 * RU: Декодирование сетевых пакетов и доставка событий у владельца VM.
 */
#include "net_stream.hpp"
#include "../data/data_internal.hpp"
#include "../movieclip_storage.hpp"
#include "monotonic_port.h"


/* [GC:] EN: Prepare native state for a live graph object and its traced references.
 * RU: Подготовить нативное состояние объекта графа с отслеживаемыми ссылками. */
FVM_NetStreamState::FVM_NetStreamState(FVM_Object *owner, FVM_Object *source, FVM_Object *clips)
    : next(0), object(owner), connection(source), targets(clips), time(0), sampled(0), ticking(false),
      paused(false), seeking(false)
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
    stream.ticking = stream.paused = stream.seeking = false;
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
FVM_Result received(FVM_Context *context, FVM_Object *target, const void *bytes, size_t count, bool success)
{
    FVM_NetStreamState *stream = state(context, target);
    if (!stream)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!success || !connected(context, stream->connection))
    {
        return status(context, target, "NetStream.Play.StreamNotFound", true);
    }
    const FVM_Result result = stream->media.read(context, bytes, count);
    if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
    {
        return status(context, target, "NetStream.Play.Failed", true);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *data = fvm_data::state(context, target);
    data->properties.find("total")->second = number(static_cast<double>(count));
    stream->time = 0;
    stream->sampled = clock();
    stream->ticking = true;
    stream->seeking = true; /* Realize the first picture even when paused before completion. */
    return status(context, target, "NetStream.Play.Start", false);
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
            if (result == FVM_OK && complete && !stream->paused)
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

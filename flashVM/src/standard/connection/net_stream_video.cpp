/* Copyright (c) 2026 bhgv
 * EN: Keep AVM1 stream-to-Video links as traced edges and publish decoded pictures.
 * RU: Связи AVM1 между потоком и Video как рёбра графа и публикация декодированных кадров.
 */
#include "net_stream.hpp"
#include "../movieclip_storage.hpp"
#include "../movieclip_video.hpp"
#include "../stage_update.hpp"

namespace
{
using namespace fvm_movieclip_storage;
const char stream_key[] = "$netStream"; /* Private attachment on the display object's backing state. */


/* [GC:] EN: Find a target in the stream's bounded traced list, or return the size limit.
 * RU: Найти получателя в ограниченном списке потока либо вернуть его предел. */
unsigned long slot(FVM_NetStreamState &stream, FVM_Object *clip)
{
    for (Slots::const_iterator it = stream.targets->indexed.begin(); it != stream.targets->indexed.end(); ++it)
    {
        if (it->second.object == clip)
        {
            return it->first;
        }
    }
    return FVM_NET_MAX_VIDEO_TARGETS;
}


/* [GC:] EN: Publish or clear one Video with the new source already committed.
 * RU: Показать кадр или очистить Video после записи нового источника. */
FVM_Result refresh(FVM_Context *context, FVM_Object *data, FVM_Object *symbol, FVM_NetStreamState *stream)
{
    if (!stream || stream->media.pixels.empty())
    {
        return fvm_movieclip_clear_video(context, data, symbol);
    }
    const FVM_Result result = fvm_movieclip_present_video(context, data, symbol, stream->media.width,
        stream->media.height, stream->media.pixels);
    return result == FVM_OK ? fvm_stage_request_update(context) : result;
}
}

namespace fvm_net
{

/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result attach(FVM_Context *context, FVM_Object *clip, unsigned count, const FVM_Value *args, FVM_Value *, void *)
{
    FVM_Object *data = 0, *symbol = 0;
    if (!count || !fvm_movieclip_video_state(clip, data, symbol))
    {
        return FVM_OK;
    }
    FVM_NetStreamState *next = args[0].type == FVM_VALUE_OBJECT ? state(context, args[0].object) : 0;
    if (!next && args[0].type != FVM_VALUE_NULL)
    {
        return FVM_OK;
    }
    FVM_Object *previous = 0;
    private_object(data, stream_key, previous);
    FVM_NetStreamState *old = state(context, previous);
    if (old == next)
    {
        return FVM_OK;
    }
    if (next)
    {
        unsigned long index = 0;
        while (index < FVM_NET_MAX_VIDEO_TARGETS && next->targets->indexed.find(index) != next->targets->indexed.end())
        {
            ++index;
        }
        if (index == FVM_NET_MAX_VIDEO_TARGETS)
        {
            return FVM_UNSUPPORTED;
        }
        next->targets->indexed[index] = object(clip);
        try
        {
            data->properties[stream_key] = object(next->object);
        }
        catch (...)
        {
            next->targets->indexed.erase(index);
            throw;
        }
    }
    else
    {
        data->properties.erase(stream_key);
    }
    if (old)
    {
        old->targets->indexed.erase(slot(*old, clip));
    }
    fvm_movieclip_reset_video(clip);
    return refresh(context, data, symbol, next);
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result present(FVM_Context *context, FVM_NetStreamState &stream)
{
    bool changed = false;
    for (Slots::iterator it = stream.targets->indexed.begin(); it != stream.targets->indexed.end();)
    {
        FVM_Object *clip = it->second.object;
        FVM_Object *data = 0, *symbol = 0, *source = 0;
        if (!fvm_movieclip_video_state(clip, data, symbol) || private_object(data, stream_key, source) != FVM_OK ||
            source != stream.object)
        {
            const unsigned long stale = it->first;
            ++it;
            stream.targets->indexed.erase(stale);
            continue;
        }
        const FVM_Result result = stream.media.pixels.empty() ? fvm_movieclip_clear_video(context, data, symbol) :
            fvm_movieclip_present_video(context, data, symbol, stream.media.width, stream.media.height,
                stream.media.pixels);
        if (result != FVM_OK)
        {
            return result;
        }
        changed = true;
        ++it;
    }
    return changed ? fvm_stage_request_update(context) : FVM_OK;
}


/* EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
bool attached(FVM_Object *video_state)
{
    return video_state->properties.find(stream_key) != video_state->properties.end();
}
}

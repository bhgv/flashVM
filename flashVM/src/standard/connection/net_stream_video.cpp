/* Copyright (c) 2026 bhgv
 * EN: Keep AVM1 stream-to-Video links as traced edges and publish decoded pictures.
 * RU: Связи AVM1 между потоком и Video как рёбра графа и публикация декодированных кадров.
 */
#include "net_stream.hpp"
#include "../camera.hpp"
#include "../movieclip_storage.hpp"
#include "../movieclip_video.hpp"
#include "../stage_update.hpp"

namespace fvm_net
{
const char video_source_key[] = "$netStream"; /* Historical edge shared by live Video sources. */
}

namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Borrow one live source's retained target table and current picture.
 * RU: Заимствовать список получателей и текущий кадр живого источника. */
struct Picture
{
    FVM_Object *targets; /* [GC:] Managed table retained by the source. */
    const fvm_detail::vector<unsigned char> *pixels; /* Borrowed RGBA8 view, null for no source. */
    unsigned int width; /* Current pixel width. */
    unsigned int height; /* Current pixel height. */
};


/* [GC:] EN: Borrow the source picture. An old revoked camera still owns its attachment list.
 * RU: Заимствовать кадр. Прежняя отключённая камера ещё владеет списком получателей. */
Picture picture(FVM_Context *context, FVM_Object *source)
{
    if (FVM_NetStreamState *stream = fvm_net::state(context, source))
    {
        const Picture result = {stream->targets, stream->receive_video ? &stream->media.pixels : 0,
                                stream->media.width, stream->media.height};
        return result;
    }
    if (fvm_camera::State *camera = fvm_camera::state(context, source))
    {
        const Picture result = {camera->targets, &fvm_net::camera_preview(source), camera->width, camera->height};
        return result;
    }
    const Picture empty = {0, 0, 0, 0};
    return empty;
}


/* [GC:] EN: Find a target in the stream's bounded traced list, or return the size limit.
 * RU: Найти получателя в ограниченном списке потока либо вернуть его предел. */
unsigned long slot(FVM_Object *targets, FVM_Object *clip)
{
    for (Slots::const_iterator it = targets->indexed.begin(); it != targets->indexed.end(); ++it)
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
FVM_Result refresh(FVM_Context *context, FVM_Object *data, FVM_Object *symbol, const Picture &source,
                   FVM_Object *producer)
{
    if (!source.pixels || source.pixels->empty())
    {
        return fvm_movieclip_clear_video(context, data, symbol);
    }
    const FVM_Result result = fvm_movieclip_present_video(context, data, symbol, source.width,
        source.height, *source.pixels, producer);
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
    FVM_Object *source = args[0].type == FVM_VALUE_OBJECT ? args[0].object : 0;
    fvm_camera::prune(context);
    const Picture next = picture(context, source);
    if ((!next.targets && args[0].type != FVM_VALUE_NULL) ||
        (source && source->resource_kind == FVM_RESOURCE_AVM1_CAMERA && source != context->avm1_camera))
    {
        return FVM_OK;
    }
    FVM_Object *previous = 0;
    private_object(data, video_source_key, previous);
    const Picture old = picture(context, previous);
    if (previous == source)
    {
        return FVM_OK;
    }
    if (next.targets)
    {
        unsigned long index = 0;
        while (index < FVM_NET_MAX_VIDEO_TARGETS && next.targets->indexed.find(index) != next.targets->indexed.end())
        {
            ++index;
        }
        if (index == FVM_NET_MAX_VIDEO_TARGETS)
        {
            return FVM_UNSUPPORTED;
        }
        next.targets->indexed[index] = object(clip);
        try
        {
            data->properties[video_source_key] = object(source);
        }
        catch (...)
        {
            next.targets->indexed.erase(index);
            throw;
        }
    }
    else
    {
        data->properties.erase(video_source_key);
    }
    if (old.targets)
    {
        old.targets->indexed.erase(slot(old.targets, clip));
    }
    fvm_movieclip_reset_video(clip);
    return refresh(context, data, symbol, next, source);
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result present(FVM_Context *context, FVM_NetStreamState &stream)
{
    fvm_stage_video_present(context, stream);
    if (!stream.receive_video)
    {
        const fvm_detail::vector<unsigned char> hidden;
        return present_live(context, stream.object, stream.targets, stream.media.width, stream.media.height, hidden);
    }
    return present_live(context, stream.object, stream.targets, stream.media.width, stream.media.height,
        stream.media.pixels);
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result present_live(FVM_Context *context, FVM_Object *owner, FVM_Object *targets,
    unsigned int width, unsigned int height, const fvm_detail::vector<unsigned char> &pixels)
{
    bool changed = false;
    for (Slots::iterator it = targets->indexed.begin(); it != targets->indexed.end();)
    {
        FVM_Object *clip = it->second.object;
        FVM_Object *data = 0, *symbol = 0, *source = 0;
        if (!fvm_movieclip_video_state(clip, data, symbol) || private_object(data, video_source_key, source) != FVM_OK ||
            source != owner)
        {
            const unsigned long stale = it->first;
            ++it;
            targets->indexed.erase(stale);
            continue;
        }
        const FVM_Result result = pixels.empty() ? fvm_movieclip_clear_video(context, data, symbol) :
            fvm_movieclip_present_video(context, data, symbol, width, height, pixels, owner);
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
    return video_state->properties.find(video_source_key) != video_state->properties.end();
}
}

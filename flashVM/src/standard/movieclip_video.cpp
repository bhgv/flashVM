/* Copyright (c) 2026 bhgv
 * EN: Maintain an independent decoder and a single presentation bitmap per video instance.
 * RU: Независимый декодер и одно изображение вывода для каждого экземпляра видео.
 */
#include "movieclip_video.hpp"
#include "bitmap_state.hpp"
#include "movieclip_storage.hpp"
#include "../core/execution_work_scope.hpp"
#include "../swf/retained_bytes.hpp"
#include "../swf/shape_graph.hpp"
#include "../swf/video.hpp"
#include <new>

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Scratch state recreated after rewind or graph transfer.
 * RU: Временное состояние, воссоздаваемое после перемотки или переноса графа. */
struct VideoCache
{
    FVM_VideoDecoder *decoder; /* Native decode history, owned exclusively by the clip. */
    long position;             /* Last consumed or skipped authored frame index. */


    /* EN: Prepare to feed the first packet. / RU: Подготовиться к чтению первого пакета. */
    VideoCache() : decoder(0), position(-1)
    {
    }

    /* EN: Close all native decoder state. / RU: Освободить состояние декодера. */
    ~VideoCache()
    {
        fvm_video_decoder_destroy(decoder);
    }
};


/* [GC:] EN: Release only native state. / RU: Освободить только нативное состояние. */
void release(void *data)
{
    delete static_cast<VideoCache *>(data);
}


/* [GC:] EN: Build the display geometry once, then replace pixels while preserving its identity.
 * RU: Создать геометрию один раз и заменять пиксели с сохранением её идентичности. */
FVM_Result show(FVM_Context *context, FVM_Object *state, unsigned width, unsigned height, bool alpha,
    bool smoothing, fvm_detail::vector<unsigned char> &pixels)
{
    FVM_Object *existing = 0;
    if (private_object(state, "swf_video_surface", existing) == FVM_OK)
    {
        FVM_BitmapState *bitmap = fvm_bitmap_pixels(existing);
        if (!bitmap || bitmap->disposed || bitmap->width != width || bitmap->height != height)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bitmap->pixels.swap(pixels);
        return FVM_OK;
    }

    FVM_Value bitmap;
    FVM_Result result = fvm_bitmap_create_pixels(context, width, height, alpha, pixels, &bitmap);
    FVM_Object *bindings = 0, *source = 0, *definition = 0;
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &bindings);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &source);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    /* [GC:] The temporary bitmap dictionary is independent of authored character IDs. */
    source->properties["bitmap_data"] = bitmap;
    bindings->indexed[1] = object(source);
    FVM_SWFShape shape;
    fvm_swf_bitmap_geometry(1, width, height,
        smoothing ? FVM_SWF_FILL_BITMAP_CLIPPED : FVM_SWF_FILL_BITMAP_CLIPPED_NEAREST, shape);
    result = fvm_swf_shape_build(context, shape, &definition, bindings);
    if (result == FVM_OK)
    {
        /* [GC:] Publish reusable geometry and its bitmap together. */
        Properties next = state->properties;
        next["paths"] = definition->properties["paths"];
        next["swf_video_surface"] = bitmap;
        state->properties.swap(next);
    }
    return result;
}


/* [GC:] EN: Advance the decoder in packet order, retaining the last produced image.
 * RU: Передать пакеты по порядку, сохраняя последний полученный кадр. */
FVM_Result decode(FVM_Context *context, VideoCache &cache, const FVM_Object *packets, long target,
    fvm_detail::vector<unsigned char> &rgba)
{
    FVM_ExecutionWorkScope work(context);
    fvm_detail::vector<unsigned char> packet;
    bool decoded = false;
    for (long index = cache.position + 1; index <= target; ++index)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        Slots::const_iterator found = packets->indexed.find((unsigned long)index);
        if (found != packets->indexed.end())
        {
            result = fvm_swf::load_block(found->second, FVM_VIDEO_MAX_PACKET, packet);
            if (result == FVM_OK)
            {
                result = fvm_video_decoder_push(cache.decoder, packet.begin(), packet.size(), decoded);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return decoded ? fvm_video_decoder_pixels(cache.decoder, rgba) : FVM_OK;
}
}


/* [GC:] EN/RU: See movieclip_video.hpp. / См. movieclip_video.hpp. */
bool fvm_movieclip_has_video_decoder(const FVM_Object *clip)
{
    return clip && clip->resource_kind == FVM_RESOURCE_MOVIECLIP && clip->release_resource == release;
}


/* [GC:] EN/RU: See movieclip_video.hpp. / См. movieclip_video.hpp. */
void fvm_movieclip_reset_video(FVM_Object *clip)
{
    if (fvm_movieclip_has_video_decoder(clip))
    {
        release(clip->resource);
        clip->resource = 0;
        clip->release_resource = 0;
    }
}


/* [GC:] EN/RU: See movieclip_video.hpp. / См. movieclip_video.hpp. */
FVM_Result fvm_movieclip_update_video(FVM_Context *context, FVM_Object *clip, FVM_Object *state)
{
    FVM_Object *symbol = 0, *packets = 0;
    if (private_object(state, "scene_symbol", symbol) != FVM_OK ||
        symbol->properties.find("video_packets") == symbol->properties.end())
    {
        return FVM_OK;
    }
    if (private_object(symbol, "video_packets", packets) != FVM_OK || packets->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const char *keys[] = {"video_width", "video_height", "video_count", "video_codec", "video_deblocking",
        "video_smoothing"};
    const unsigned long limits[] = {FVM_VIDEO_MAX_EXTENT, FVM_VIDEO_MAX_EXTENT, 65535, FVM_VIDEO_SCREEN2, 5, 1};
    unsigned long fields[sizeof(limits) / sizeof(limits[0])];
    for (size_t index = 0; index < sizeof(limits) / sizeof(limits[0]); ++index)
    {
        if (integer_field(symbol, keys[index], limits[index], fields[index]) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    unsigned long ratio = 0;
    if (!fields[2] || (state->properties.find("ratio") != state->properties.end() &&
        integer_field(state, "ratio", fields[2] - 1, ratio) != FVM_OK))
    {
        return FVM_INVALID_ARGUMENT;
    }
    VideoCache *cache = fvm_movieclip_has_video_decoder(clip) ? static_cast<VideoCache *>(clip->resource) : 0;
    const bool rewind = cache && cache->position > (long)ratio;
    if (rewind)
    {
        fvm_movieclip_reset_video(clip);
        cache = 0;
    }
    if (!cache)
    {
        if (clip->resource || clip->release_resource)
        {
            return FVM_INVALID_ARGUMENT;
        }
        cache = new (std::nothrow) VideoCache;
        if (!cache)
        {
            return FVM_OUT_OF_MEMORY;
        }
        FVM_Result result = fvm_video_decoder_create((unsigned)fields[3], (unsigned)fields[0],
            (unsigned)fields[1], (unsigned)fields[4], &cache->decoder);
        if (result != FVM_OK)
        {
            delete cache;
            return result;
        }
        clip->resource = cache;
        clip->release_resource = release;
    }
    if (cache->position == (long)ratio)
    {
        return FVM_OK;
    }

    fvm_detail::vector<unsigned char> rgba;
    FVM_Result result;
    try
    {
        result = decode(context, *cache, packets, (long)ratio, rgba);
        if (result == FVM_OK && !rgba.empty())
        {
            result = show(context, state, (unsigned)fields[0], (unsigned)fields[1], fields[3] == FVM_VIDEO_VP6_ALPHA,
                fields[5] != 0, rgba);
        }
        else if (result == FVM_OK && state->properties.find("swf_video_surface") != state->properties.end() &&
                 cache->position < 0)
        {
            /* [GC:] A rewind before the first packet has no picture to retain. */
            state->properties["paths"] = symbol->properties["paths"];
            state->properties.erase("swf_video_surface");
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result == FVM_OK)
    {
        cache->position = (long)ratio;
    }
    else
    {
        fvm_movieclip_reset_video(clip);
    }
    return result;
}

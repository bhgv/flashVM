/* Copyright (c) 2026 bhgv
 * EN: Maintain an independent decoder and a single presentation bitmap per video instance.
 * RU: Независимый декодер и одно изображение вывода для каждого экземпляра видео.
 */
#include "movieclip_video.hpp"
#include "connection/net_video_access.hpp"
#include "connection/net_stream.hpp"
#include "bitmap_state.hpp"
#include "movieclip_storage.hpp"
#include "stage_update.hpp"
#include "scene_constants.h"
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
    bool smoothing, unsigned display_width, unsigned display_height, fvm_detail::vector<unsigned char> &pixels,
    FVM_Object *producer = 0)
{
    FVM_Object *existing = 0;
    if (private_object(state, "swf_video_surface", existing) == FVM_OK)
    {
        FVM_BitmapState *bitmap = fvm_bitmap_pixels(existing);
        if (!bitmap || bitmap->disposed)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (bitmap->width == width && bitmap->height == height)
        {
            fvm_video_stamp(*existing, producer);
            bitmap->pixels.swap(pixels);
            return FVM_OK;
        }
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
    fvm_video_stamp(*bitmap.object, producer);
    /* [GC:] The temporary bitmap dictionary is independent of authored character IDs. */
    source->properties["bitmap_data"] = bitmap;
    bindings->indexed[1] = object(source);
    FVM_SWFShape shape;
    fvm_swf_bitmap_geometry(1, display_width, display_height,
        smoothing ? FVM_SWF_FILL_BITMAP_CLIPPED : FVM_SWF_FILL_BITMAP_CLIPPED_NEAREST, shape);
    shape.paints[0].bitmap_matrix.xx = static_cast<double>(display_width) / width;
    shape.paints[0].bitmap_matrix.yy = static_cast<double>(display_height) / height;
    result = fvm_swf_shape_build(context, shape, &definition, bindings);
    if (result == FVM_OK)
    {
        /* [GC:] Publish reusable geometry and its bitmap together. */
        Properties next = state->properties;
        next["paths"] = definition->properties["paths"];
        next["swf_video_surface"] = bitmap;
        next["swf_video_width"] = number(width);
        next["swf_video_height"] = number(height);
        next.erase("swf_video_clear_ratio");
        state->properties.swap(next);
    }
    return result;
}


/* [GC:] EN: Advance the decoder in packet order, retaining the last produced image.
 * RU: Передать пакеты по порядку, сохраняя последний полученный кадр. */
FVM_Result decode(FVM_Context *context, VideoCache &cache, const FVM_Object *packets, long target,
    long cleared, fvm_detail::vector<unsigned char> &rgba)
{
    FVM_ExecutionWorkScope work(context);
    fvm_detail::vector<unsigned char> packet;
    long picture = -1;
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
            bool decoded = false;
            result = fvm_swf::load_block(found->second, FVM_VIDEO_MAX_PACKET, packet);
            if (result == FVM_OK)
            {
                result = fvm_video_decoder_push(cache.decoder, packet.begin(), packet.size(), decoded);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            if (decoded)
            {
                picture = index;
            }
        }
    }
    return picture >= 0 && (picture > cleared || target < cleared) ? fvm_video_decoder_pixels(cache.decoder, rgba) :
        FVM_OK;
}
}


/* [GC:] EN/RU: See movieclip_video.hpp. / См. movieclip_video.hpp. */
bool fvm_movieclip_has_video_decoder(const FVM_Object *clip)
{
    return clip && clip->resource_kind == FVM_RESOURCE_MOVIECLIP && clip->release_resource == release;
}


/* [GC:] EN/RU: See movieclip_video.hpp. / См. movieclip_video.hpp. */
bool fvm_video_symbol(const FVM_Object *symbol)
{
    return symbol && symbol->properties.find("video_packets") != symbol->properties.end();
}


/* [GC:] EN/RU: See movieclip_video.hpp. / См. movieclip_video.hpp. */
bool fvm_movieclip_video_state(FVM_Object *clip, FVM_Object *&data, FVM_Object *&symbol)
{
    return state(clip, data) == FVM_OK && private_object(data, "scene_symbol", symbol) == FVM_OK &&
        fvm_video_symbol(symbol);
}


/* [GC:] EN/RU: See movieclip_video.hpp. / См. movieclip_video.hpp. */
FVM_Result fvm_movieclip_clear_video(FVM_Context *context, FVM_Object *state, FVM_Object *symbol)
{
    FVM_Value blank;
    if (field(symbol, "paths", blank) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long ratio = 0;
    if (state->properties.find("ratio") != state->properties.end() &&
        integer_field(state, "ratio", FVM_SCENE_MAX_CHARACTER_ID, ratio) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Properties next = state->properties;
    next["paths"] = blank;
    next["swf_video_clear_ratio"] = number(ratio);
    next.erase("swf_video_surface");
    state->properties.swap(next);
    return fvm_stage_request_update(context);
}


/* [GC:] EN/RU: See movieclip_video.hpp. / См. movieclip_video.hpp. */
FVM_Result fvm_movieclip_smooth_video(FVM_Context *context, FVM_Object *state, bool smoothing)
{
    FVM_Object *paint = 0;
    if (state->properties.find("swf_video_surface") != state->properties.end())
    {
        FVM_Object *paths = 0;
        if (private_object(state, "paths", paths) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Slots::const_iterator part = paths->indexed.find(0);
        if (part == paths->indexed.end() || part->second.type != FVM_VALUE_OBJECT ||
            private_object(part->second.object, "bitmap", paint) != FVM_OK ||
            paint->properties.find("smoothing") == paint->properties.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    const FVM_Value enabled = number(smoothing ? 1 : 0);
    state->properties["video_smoothing"] = enabled;
    if (paint)
    {
        paint->properties.find("smoothing")->second = enabled;
    }
    return fvm_stage_request_update(context);
}


/* [GC:] EN/RU: See movieclip_video.hpp. / См. movieclip_video.hpp. */
void fvm_movieclip_deblock_video(FVM_Object *clip, FVM_Object *state, unsigned deblocking)
{
    state->properties["video_deblocking"] = number(deblocking);
    if (fvm_movieclip_has_video_decoder(clip))
    {
        fvm_video_decoder_deblocking(static_cast<VideoCache *>(clip->resource)->decoder, deblocking);
    }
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
    if (private_object(state, "scene_symbol", symbol) != FVM_OK || !fvm_video_symbol(symbol))
    {
        return FVM_OK;
    }
    if (fvm_net::attached(state))
    {
        return FVM_OK;
    }
    if (private_object(symbol, "video_packets", packets) != FVM_OK || packets->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const char *keys[] = {"video_width", "video_height", "video_count", "video_codec", "video_deblocking",
        "video_smoothing"};
    const unsigned long limits[] = {FVM_VIDEO_MAX_EXTENT, FVM_VIDEO_MAX_EXTENT, FVM_SCENE_MAX_CHARACTER_ID,
        FVM_VIDEO_SCREEN2, FVM_VIDEO_DEBLOCKING_MAX, 1};
    unsigned long fields[sizeof(limits) / sizeof(limits[0])];
    for (size_t index = 0; index < sizeof(limits) / sizeof(limits[0]); ++index)
    {
        const bool instance_option = index >= 4 && state->properties.find(keys[index]) != state->properties.end();
        if (integer_field(instance_option ? state : symbol, keys[index], limits[index], fields[index]) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    unsigned long ratio = 0;
    if (!fields[2])
    {
        return FVM_OK;
    }
    if (state->properties.find("ratio") != state->properties.end() &&
        integer_field(state, "ratio", fields[2] - 1, ratio) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long clear_ratio = 0;
    const bool cleared = state->properties.find("swf_video_clear_ratio") != state->properties.end();
    if (cleared && integer_field(state, "swf_video_clear_ratio", fields[2] - 1, clear_ratio) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (packets->indexed.empty())
    {
        return FVM_OK;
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
        result = decode(context, *cache, packets, (long)ratio, cleared ? (long)clear_ratio : -1L, rgba);
        if (result == FVM_OK && !rgba.empty())
        {
            result = show(context, state, (unsigned)fields[0], (unsigned)fields[1], fields[3] == FVM_VIDEO_VP6_ALPHA,
                fields[5] != 0, (unsigned)fields[0], (unsigned)fields[1], rgba);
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


/* [GC:] EN/RU: See movieclip_video.hpp. / См. movieclip_video.hpp. */
FVM_Result fvm_movieclip_present_video(FVM_Context *context, FVM_Object *state, FVM_Object *symbol,
    unsigned width, unsigned height, const fvm_detail::vector<unsigned char> &rgba, FVM_Object *producer)
{
    unsigned long display_width = 0, display_height = 0, smoothing = 0;
    if (integer_field(symbol, "video_width", FVM_VIDEO_MAX_EXTENT, display_width) != FVM_OK ||
        integer_field(symbol, "video_height", FVM_VIDEO_MAX_EXTENT, display_height) != FVM_OK ||
        (integer_field(state, "video_smoothing", 1, smoothing) != FVM_OK &&
         integer_field(symbol, "video_smoothing", 1, smoothing) != FVM_OK))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<unsigned char> pixels(rgba);
    return show(context, state, width, height, false, smoothing != 0, static_cast<unsigned>(display_width),
        static_cast<unsigned>(display_height), pixels, producer);
}

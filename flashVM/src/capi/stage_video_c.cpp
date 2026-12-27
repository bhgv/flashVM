/* Copyright (c) 2026 bhgv
 * EN: Shared host video plane C API, separate from the renderer and decoder.
 * RU: Общий C API видеоплоскостей хоста, отдельно от рендера и декодера.
 */
#include "../core/runtime.hpp"
#include "../core/stage_video.hpp"
#include "../avm2/stage_video_objects.hpp"
#include "../standard/connection/net_stream.hpp"
#include <cfloat>
#include <cstring>

namespace
{


/* EN: Owner-thread phase validation, no mutation.
 * RU: Проверить фазу потока владельца, без изменений. */
bool usable(const FVM_Context *context)
{
    return context && !context->destroying && !context->gc_collecting && !context->gc_releasing;
}


/* EN: Detect NaN and infinity without C99 or OS math dependencies.
 * RU: Обнаружить NaN и бесконечность, без C99 и зависимостей ОС. */
bool finite(double value)
{
    return value >= -DBL_MAX && value <= DBL_MAX;
}
}


/* EN/RU: See flashvm/stage_video.h. / См. flashvm/stage_video.h. */
extern "C" FVM_Result fvm_stage_video_configure(FVM_Context *context, unsigned int count)
{
    if (!usable(context) || count > FVM_STAGE_VIDEO_MAX_PLANES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_StageVideoHost &host = context->stage_video;
    if (count == host.count)
    {
        return FVM_OK;
    }
    if (count < host.count)
    {
        fvm_avm2::retire_stage_video_handles(context, count);
    }
    for (unsigned int i = count; i < host.count; ++i)
    {
        host.detach(i);
        host.planes[i] = FVM_StageVideoPlane();
    }
    for (unsigned int i = host.count; i < count; ++i)
    {
        host.changed(i);
    }
    host.count = count;
    return fvm_stage_request_update(context);
}


/* EN/RU: See flashvm/stage_video.h. / См. flashvm/stage_video.h. */
extern "C" FVM_Result fvm_stage_video_count(FVM_Context *context, unsigned int *out)
{
    if (!usable(context) || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = context->stage_video.count;
    return FVM_OK;
}


/* [GC:] EN/RU: See flashvm/stage_video.h. / См. flashvm/stage_video.h. */
extern "C" FVM_Result fvm_stage_video_attach(FVM_Context *context, unsigned int index, FVM_Object *stream)
{
    if (!usable(context) || index >= context->stage_video.count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NetStreamState *native = stream ? fvm_net::state(context, stream) : 0;
    if (stream && !native)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_StageVideoHost &host = context->stage_video;
    FVM_StageVideoPlane &plane = host.planes[index];
    if ((!stream && plane.source < 0) ||
        (plane.source >= 0 && host.sources[plane.source].stream == stream))
    {
        return FVM_OK;
    }
    host.detach(index);
    if (native)
    {
        unsigned int slot = 0;
        while (slot < FVM_STAGE_VIDEO_MAX_PLANES && host.sources[slot].stream != stream)
        {
            ++slot;
        }
        if (slot < FVM_STAGE_VIDEO_MAX_PLANES)
        {
            ++host.sources[slot].refs;
            plane.source = static_cast<int>(slot);
        }
        else
        {
            /* [GC:] EN: With this plane detached, a free source slot always exists.
             * RU: После отвязки этой плоскости всегда есть свободный слот. */
            slot = 0;
            while (slot < FVM_STAGE_VIDEO_MAX_PLANES && host.sources[slot].refs)
            {
                ++slot;
            }
            if (slot == FVM_STAGE_VIDEO_MAX_PLANES)
            {
                return FVM_ERROR;
            }
            FVM_StageVideoSource &source = host.sources[slot];
            source.stream = stream;
            source.refs = 1;
            plane.source = static_cast<int>(slot);
            /* EN: Like Video.attachNetStream, start from the cached picture.
             * RU: Как Video.attachNetStream, начать с кэшированного кадра. */
            fvm_stage_video_present(context, *native);
        }
    }
    host.changed(index);
    return fvm_stage_request_update(context);
}


/* EN/RU: See flashvm/stage_video.h. / См. flashvm/stage_video.h. */
extern "C" FVM_Result fvm_stage_video_place(FVM_Context *context, unsigned int index,
    const FVM_StageVideoPlacement *placement)
{
    if (!usable(context) || index >= context->stage_video.count || !placement ||
        !finite(placement->x) || !finite(placement->y) ||
        !finite(placement->width) || placement->width < 0 ||
        !finite(placement->height) || placement->height < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_StageVideoHost &host = context->stage_video;
    FVM_StageVideoPlacement &old = host.planes[index].placement;
    if (old.x == placement->x && old.y == placement->y && old.width == placement->width &&
        old.height == placement->height && old.depth == placement->depth)
    {
        return FVM_OK;
    }
    old = *placement;
    host.changed(index);
    return fvm_stage_request_update(context);
}


/* EN/RU: See flashvm/stage_video.h. / См. flashvm/stage_video.h. */
extern "C" FVM_Result fvm_stage_video_get_sampling(FVM_Context *context, unsigned int index,
    FVM_StageVideoSampling *out)
{
    if (!usable(context) || index >= context->stage_video.count || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = context->stage_video.planes[index].sampling;
    return FVM_OK;
}


/* EN/RU: See flashvm/stage_video.h. / См. flashvm/stage_video.h. */
extern "C" FVM_Result fvm_stage_video_set_sampling(FVM_Context *context, unsigned int index,
    const FVM_StageVideoSampling *sampling)
{
    /* EN: Ordered range comparisons reject NaN and infinity as well.
     * RU: Упорядоченные сравнения диапазонов отвергают NaN и бесконечность. */
    if (!usable(context) || index >= context->stage_video.count || !sampling ||
        !(sampling->pan_x >= FVM_STAGE_VIDEO_PAN_MIN && sampling->pan_x <= FVM_STAGE_VIDEO_PAN_MAX &&
          sampling->pan_y >= FVM_STAGE_VIDEO_PAN_MIN && sampling->pan_y <= FVM_STAGE_VIDEO_PAN_MAX &&
          sampling->zoom_x >= FVM_STAGE_VIDEO_ZOOM_MIN && sampling->zoom_x <= FVM_STAGE_VIDEO_ZOOM_MAX &&
          sampling->zoom_y >= FVM_STAGE_VIDEO_ZOOM_MIN && sampling->zoom_y <= FVM_STAGE_VIDEO_ZOOM_MAX))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_StageVideoHost &host = context->stage_video;
    FVM_StageVideoSampling &old = host.planes[index].sampling;
    if (old.pan_x == sampling->pan_x && old.pan_y == sampling->pan_y &&
        old.zoom_x == sampling->zoom_x && old.zoom_y == sampling->zoom_y)
    {
        return FVM_OK;
    }
    old = *sampling;
    host.changed(index);
    return fvm_stage_request_update(context);
}


/* EN/RU: See flashvm/stage_video.h. / См. flashvm/stage_video.h. */
extern "C" FVM_Result fvm_stage_video_info(FVM_Context *context, unsigned int index, FVM_StageVideoInfo *out)
{
    if (!usable(context) || index >= context->stage_video.count || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_StageVideoHost &host = context->stage_video;
    const FVM_StageVideoPlane &plane = host.planes[index];
    FVM_StageVideoInfo info;
    std::memset(&info, 0, sizeof(info));
    info.struct_size = sizeof(info);
    info.revision = plane.revision;
    info.placement = plane.placement;
    info.attached = plane.source >= 0 ? 1 : 0;
    info.frame_status = FVM_NOT_FOUND;
    info.video_width = 0;
    info.video_height = 0;
    info.frame_bytes = 0;
    if (info.attached)
    {
        const FVM_StageVideoSource &source = host.sources[plane.source];
        info.frame_status = source.status;
        info.video_width = source.width;
        info.video_height = source.height;
        info.frame_bytes = source.bytes;
    }
    *out = info;
    return FVM_OK;
}


/* EN/RU: See flashvm/stage_video.h. / См. flashvm/stage_video.h. */
extern "C" FVM_Result fvm_stage_video_copy(FVM_Context *context, unsigned int index,
    unsigned long revision, void *dst, size_t capacity)
{
    if (!usable(context) || index >= context->stage_video.count || !dst)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_StageVideoHost &host = context->stage_video;
    const FVM_StageVideoPlane &plane = host.planes[index];
    if (!revision || revision != plane.revision || plane.source < 0)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_StageVideoSource &source = host.sources[plane.source];
    if (source.status != FVM_OK)
    {
        return source.status;
    }
    if (capacity < source.bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    std::memcpy(dst, source.pixels, source.bytes);
    return FVM_OK;
}

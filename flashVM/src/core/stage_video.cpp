/* Copyright (c) 2026 bhgv
 * EN: Copy only due video pictures, once per attached source.
 * RU: Копировать только готовые к выводу видеокадры, один раз на источник.
 */
#include "runtime.hpp"
#include "stage_video.hpp"
#include "../avm2/stage_video_objects.hpp"
#include "../standard/connection/net_stream.hpp"
#include <cstring>
#include <new>


/* EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
FVM_StageVideoSource::FVM_StageVideoSource()
    : object(0), refs(0), pixels(0), bytes(0), width(0), height(0), rotation(0), status(FVM_NOT_FOUND)
{
}


/* EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
FVM_StageVideoSource::~FVM_StageVideoSource()
{
    delete[] pixels;
}


/* EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
void FVM_StageVideoSource::clear(FVM_Result result)
{
    delete[] pixels;
    pixels = 0;
    bytes = 0;
    width = 0;
    height = 0;
    rotation = 0;
    status = result;
}


/* EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
FVM_StageVideoPlane::FVM_StageVideoPlane() : placement(), sampling(), revision(0),
    rotation(FVM_STAGE_VIDEO_ROTATION_AUTO), source(-1)
{
    sampling.pan_x = FVM_STAGE_VIDEO_PAN_CENTER;
    sampling.pan_y = FVM_STAGE_VIDEO_PAN_CENTER;
    sampling.zoom_x = FVM_STAGE_VIDEO_ZOOM_MIN;
    sampling.zoom_y = FVM_STAGE_VIDEO_ZOOM_MIN;
}


/* EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
FVM_StageVideoHost::FVM_StageVideoHost() : count(0), sequence(0)
{
}


/* EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
int FVM_StageVideoHost::angle(unsigned int index) const
{
    const FVM_StageVideoPlane &plane = planes[index];
    if (plane.rotation != FVM_STAGE_VIDEO_ROTATION_AUTO)
    {
        return plane.rotation;
    }
    return plane.source < 0 ? 0 : static_cast<int>(sources[plane.source].rotation);
}


/* EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
void FVM_StageVideoHost::changed(unsigned int index)
{
    if (!++sequence)
    {
        ++sequence;
    }
    planes[index].revision = sequence;
}


/* [GC:] EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
void FVM_StageVideoHost::detach(unsigned int index)
{
    FVM_StageVideoPlane &plane = planes[index];
    if (plane.source < 0)
    {
        return;
    }
    FVM_StageVideoSource &source = sources[plane.source];
    plane.source = -1;
    if (!--source.refs)
    {
        source.object = 0;
        source.clear(FVM_NOT_FOUND);
    }
    changed(index);
}

namespace
{


/* EN: Return the per-context retained RGBA budget, limited by config.
 * RU: Вернуть объём удерживаемого RGBA контекста с учётом config. */
size_t budget(const FVM_Context *context)
{
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    return configured && configured < FVM_STAGE_VIDEO_RGBA_BUDGET ?
        static_cast<size_t>(configured) : static_cast<size_t>(FVM_STAGE_VIDEO_RGBA_BUDGET);
}


/* EN: Update the revisions of all consumers of one source slot and wake the host.
 * No script is called, and ordinary Video presentation remains independent.
 * RU: Обновить revision всех получателей слота и разбудить хост.
 * Без вызова скрипта; обычный Video остаётся независимым. */
void wake(FVM_Context *context, unsigned int slot)
{
    FVM_StageVideoHost &host = context->stage_video;
    for (unsigned int i = 0; i < host.count; ++i)
    {
        if (host.planes[i].source == static_cast<int>(slot))
        {
            host.changed(i);
        }
    }
    fvm_stage_request_update(context);
}


/* EN: Replace source snapshot with the selected frame, or clear on error.
 * Check bounds before multiplying and allocating. Reuse equal-sized storage.
 * RU: Заменить снимок кадром или очистить при ошибке. Проверить размеры
 * до умножения и выделения. Переиспользовать буфер того же размера. */
void capture(FVM_Context *context, unsigned int slot, unsigned int width,
    unsigned int height, const unsigned char *pixels, size_t count)
{
    FVM_StageVideoHost &host = context->stage_video;
    FVM_StageVideoSource &source = host.sources[slot];
    if (!count)
    {
        source.clear(FVM_NOT_FOUND);
        return;
    }
    size_t available = budget(context);
    for (unsigned int i = 0; i < FVM_STAGE_VIDEO_MAX_PLANES; ++i)
    {
        if (i != slot)
        {
            available -= host.sources[i].bytes;
        }
    }
    if (!width || !height || !pixels)
    {
        source.clear(FVM_ERROR);
        return;
    }
    if (width > available / 4U ||
        height > available / (static_cast<size_t>(width) * 4U))
    {
        source.clear(FVM_OUT_OF_MEMORY);
        return;
    }
    if (count != static_cast<size_t>(width) * height * 4U)
    {
        source.clear(FVM_ERROR);
        return;
    }
    if (source.bytes != count)
    {
        unsigned char *next = new (std::nothrow) unsigned char[count];
        if (!next)
        {
            source.clear(FVM_OUT_OF_MEMORY);
            return;
        }
        delete[] source.pixels;
        source.pixels = next;
        source.bytes = count;
    }
    std::memcpy(source.pixels, pixels, count);
    source.width = width;
    source.height = height;
    source.status = FVM_OK;
}
}


/* EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
void fvm_stage_video_present(FVM_Context *context, FVM_NetStreamState &stream)
{
    const size_t count = stream.receive_video ? stream.media.pixels.size() : 0;
    fvm_stage_video_present_picture(context, stream.object, stream.media.width,
        stream.media.height, count ? stream.media.pixels.begin() : 0, count, stream.media.rotation);
}


/* EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
void fvm_stage_video_present_picture(FVM_Context *context, FVM_Object *object,
    unsigned int width, unsigned int height, const unsigned char *pixels, size_t count,
    unsigned int rotation)
{
    if (!object)
    {
        return;
    }
    FVM_StageVideoHost &host = context->stage_video;
    for (unsigned int i = 0; i < FVM_STAGE_VIDEO_MAX_PLANES; ++i)
    {
        if (host.sources[i].object == object)
        {
            capture(context, i, width, height, pixels, count);
            host.sources[i].rotation = host.sources[i].status == FVM_OK ? rotation : 0;
            wake(context, i);
            return;
        }
    }
}


/* EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
void fvm_stage_video_clear_stream(FVM_Context *context, FVM_Object *stream)
{
    fvm_stage_video_present_picture(context, stream, 0, 0, 0, 0);
}


/* [GC:] EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
void fvm_stage_video_revoke_source(FVM_Context *context, FVM_Object *object)
{
    if (!object)
    {
        return;
    }
    FVM_StageVideoHost &host = context->stage_video;
    bool changed = false;
    for (unsigned int i = 0; i < host.count; ++i)
    {
        const int slot = host.planes[i].source;
        if (slot >= 0 && host.sources[slot].object == object)
        {
            host.detach(i);
            changed = true;
        }
    }
    if (changed)
    {
        fvm_stage_request_update(context);
    }
}


/* [GC:] EN/RU: See stage_video.hpp. / См. stage_video.hpp. */
void fvm_stage_video_reset(FVM_Context *context)
{
    fvm_avm2::retire_stage_video_handles(context, 0);
    FVM_StageVideoHost &host = context->stage_video;
    for (unsigned int i = 0; i < host.count; ++i)
    {
        host.detach(i);
        host.planes[i] = FVM_StageVideoPlane();
        host.changed(i);
    }
    if (host.count)
    {
        fvm_stage_request_update(context);
    }
}

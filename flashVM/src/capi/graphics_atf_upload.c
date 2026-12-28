/* Copyright (c) 2026 bhgv
 * EN: Decode all admitted ATF subresources into one transactional upload.
 * RU: Декодировать все допустимые подресурсы ATF в одну транзакцию.
 */
#include "graphics_atf_private.h"
#include "graphics_device_internal.h"
#include <stdlib.h>


/* EN: Fill the supplied full texture copy with all encoded face/mip spans,
 * leaving the preloaded tail intact. Layout queried from the live handle.
 * RU: Заполнить копию всей текстуры гранями/mip из ATF, сохраняя загруженный
 * хвост. Разметка запрашивается по живому токену. */
static FVM_Result decode(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    const FvmAtfPlan *plan, unsigned char *pixels)
{
    unsigned int face;
    for (face = 0; face < plan->info.faces; ++face)
    {
        unsigned int level;
        for (level = 0; level < plan->info.levels; ++level)
        {
            FVM_GraphicsTextureLevel span;
            FVM_Result result;
            span.struct_size = sizeof(span);
            result = fvm_graphics_texture_level(device, texture, face, level, &span);
            if (result != FVM_OK)
            {
                return result;
            }
            if (plan->codec == ATF_CODEC_ETC)
            {
                result = fvm_atf_decode_etc1(&plan->spans[face][level],
                    plan->info.format, pixels + span.offset);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            else if (plan->codec == ATF_CODEC_ETC2)
            {
                result = fvm_atf_decode_etc2(&plan->spans[face][level],
                    plan->info.format, pixels + span.offset);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            else if (plan->codec == ATF_CODEC_PVRTC)
            {
                fvm_atf_decode_pvrtc(&plan->spans[face][level], plan->info.format, pixels + span.offset);
            }
            else
            {
                fvm_atf_decode_level(&plan->spans[face][level], plan->info.format, pixels + span.offset);
            }
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_atf.h. */
FVM_API FVM_Result fvm_graphics_texture_upload_atf(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, const void *data, size_t available_bytes,
    size_t max_scratch_bytes)
{
    FvmAtfPlan plan;
    DeviceBuffer *entry = fvm_graphics_device_lookup(device, texture);
    unsigned char *copy;
    FVM_Result result;
    if (!entry || !entry->native || !entry->texture.faces)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_atf_plan(data, available_bytes, &plan);
    if (result != FVM_OK)
    {
        return result;
    }
    if (entry->texture.width != plan.info.width || entry->texture.height != plan.info.height ||
        entry->texture.faces != plan.info.faces || entry->texture.levels < plan.info.levels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if ((entry->encoding == FVM_GRAPHICS_TEXTURE_DXT1 && plan.info.format != FVM_GRAPHICS_ATF_RAW_DXT1) ||
        (entry->encoding == FVM_GRAPHICS_TEXTURE_DXT5 && plan.info.format != FVM_GRAPHICS_ATF_RAW_DXT5))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (entry->texture.bytes > max_scratch_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (entry->texture.levels > plan.info.levels && !device->geometry.buffer_read)
    {
        return FVM_UNSUPPORTED;
    }
    copy = (unsigned char *)malloc(entry->texture.bytes);
    if (!copy)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (entry->texture.levels > plan.info.levels)
    {
        result = device->geometry.buffer_read(device->state, entry->native, 0, copy, entry->texture.bytes);
    }
    if (result == FVM_OK)
    {
        result = decode(device, texture, &plan, copy);
    }
    if (result == FVM_OK)
    {
        result = device->backend.buffer_upload(device->state, entry->native, 0, copy, entry->texture.bytes);
    }
    free(copy);
    if (result == FVM_OK && device->target.colors && texture.token == device->target.texture.token)
    {
        device->target.colors_dirty = 1;
    }
    return result;
}

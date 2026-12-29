/* Copyright (c) 2026 bhgv
 * EN: Decode all admitted ATF subresources into one transactional upload.
 * RU: Декодировать все допустимые подресурсы ATF в одну транзакцию.
 */
#include "graphics_atf_upload_private.h"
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
            result = fvm_atf_decode_span(plan, face, level, pixels + span.offset);
            if (result != FVM_OK)
            {
                return result;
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
    if (!entry || !entry->native || !entry->texture.faces || entry->rectangle ||
        entry->encoding == FVM_GRAPHICS_TEXTURE_RGBA16F)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_atf_plan(data, available_bytes, &plan);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_atf_target(device, texture, &plan.info, &entry);
    if (result != FVM_OK)
    {
        return result;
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
        result = fvm_atf_publish(device, texture, entry, 0, plan.info.levels, copy);
    }
    free(copy);
    return result;
}

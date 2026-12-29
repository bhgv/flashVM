/* Copyright (c) 2026 bhgv
 * EN: Atomic owner-thread publication of immutable ATF images.
 * RU: Атомарная публикация неизменяемого ATF в потоке владельца.
 */
#include "graphics_atf_upload_private.h"
#include "graphics_streaming.h"
#include <stdlib.h>
#include <string.h>


/* EN: Validate a matching destination range and return its first-face byte
 * offset. All selectors and dimensions checked before reading the provider.
 * RU: Проверить диапазон назначения и вернуть смещение в первой грани.
 * Все индексы и размеры проверяются до обращения к провайдеру. */
static FVM_Result target_at(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    const FVM_GraphicsAtfInfo *info, unsigned int first_level, DeviceBuffer **out,
    size_t *offset)
{
    DeviceBuffer *entry = fvm_graphics_device_lookup(device, texture);
    FVM_GraphicsTextureLevel span;
    if (!entry || !entry->native || !entry->texture.faces || entry->rectangle ||
        entry->encoding == FVM_GRAPHICS_TEXTURE_RGBA16F ||
        entry->texture.faces != info->faces || first_level >= entry->texture.levels ||
        info->levels > entry->texture.levels - first_level ||
        (entry->encoding == FVM_GRAPHICS_TEXTURE_DXT1 && info->format != FVM_GRAPHICS_ATF_RAW_DXT1) ||
        (entry->encoding == FVM_GRAPHICS_TEXTURE_DXT5 && info->format != FVM_GRAPHICS_ATF_RAW_DXT5))
    {
        return FVM_INVALID_ARGUMENT;
    }
    span.struct_size = sizeof(span);
    if (fvm_graphics_texture_level(device, texture, 0, first_level, &span) != FVM_OK ||
        span.width != info->width || span.height != info->height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = entry;
    *offset = span.offset;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_atf_upload_private.h. */
FVM_Result fvm_atf_target(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    const FVM_GraphicsAtfInfo *info, DeviceBuffer **out)
{
    size_t offset;
    return target_at(device, texture, info, 0, out, &offset);
}


/* EN/RU: Contract/Договор — graphics_atf_image_private.h. */
FVM_Result fvm_atf_publish(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    DeviceBuffer *entry, unsigned int first_level, unsigned int levels, const unsigned char *pixels)
{
    FVM_Result result = device->backend.buffer_upload(device->state, entry->native,
        0, pixels, entry->texture.bytes);
    if (result == FVM_OK)
    {
        unsigned int face;
        for (face = 0; face < entry->texture.faces; ++face)
        {
            fvm_graphics_streaming_uploaded(entry, face, first_level, levels);
        }
    }
    if (result == FVM_OK && !first_level && device->target.colors && texture.token == device->target.texture.token)
    {
        device->target.colors_dirty = 1;
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_atf.h. */
FVM_API FVM_Result fvm_graphics_texture_upload_atf_image_at(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int first_level,
    const FVM_GraphicsAtfImage *image, size_t max_scratch_bytes)
{
    DeviceBuffer *entry;
    size_t offset;
    const unsigned char *pixels;
    unsigned char *copy;
    FVM_Result result;
    if (!image)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = target_at(device, texture, &image->info, first_level, &entry, &offset);
    if (result != FVM_OK)
    {
        return result;
    }
    pixels = (const unsigned char *)(image + 1);
    if (!first_level && entry->texture.levels == image->info.levels)
    {
        return fvm_atf_publish(device, texture, entry, first_level, image->info.levels, pixels);
    }
    if (entry->texture.bytes > max_scratch_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!device->geometry.buffer_read)
    {
        return FVM_UNSUPPORTED;
    }
    copy = (unsigned char *)malloc(entry->texture.bytes);
    if (!copy)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = device->geometry.buffer_read(device->state, entry->native,
        0, copy, entry->texture.bytes);
    if (result == FVM_OK)
    {
        const size_t face_bytes = image->info.rgba_bytes / image->info.faces;
        unsigned int face;
        for (face = 0; face < image->info.faces; ++face)
        {
            memcpy(copy + (size_t)face * entry->texture.face_bytes + offset,
                pixels + (size_t)face * face_bytes, face_bytes);
        }
        result = fvm_atf_publish(device, texture, entry, first_level, image->info.levels, copy);
    }
    free(copy);
    return result;
}


/* EN/RU: Contract/Договор — graphics_atf.h. */
FVM_API FVM_Result fvm_graphics_texture_upload_atf_image(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, const FVM_GraphicsAtfImage *image, size_t max_scratch_bytes)
{
    return fvm_graphics_texture_upload_atf_image_at(device, texture, 0, image, max_scratch_bytes);
}

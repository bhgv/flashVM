/* Copyright (c) 2026 bhgv
 * EN: Atomic owner-thread publication of immutable ATF images.
 * RU: Атомарная публикация неизменяемого ATF в потоке владельца.
 */
#include "graphics_atf_upload_private.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: Contract/Договор — graphics_atf_image_private.h. */
FVM_Result fvm_atf_target(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    const FVM_GraphicsAtfInfo *info, DeviceBuffer **out)
{
    DeviceBuffer *entry = fvm_graphics_device_lookup(device, texture);
    if (!entry || !entry->native || !entry->texture.faces ||
        entry->texture.width != info->width || entry->texture.height != info->height ||
        entry->texture.faces != info->faces || entry->texture.levels < info->levels ||
        (entry->encoding == FVM_GRAPHICS_TEXTURE_DXT1 && info->format != FVM_GRAPHICS_ATF_RAW_DXT1) ||
        (entry->encoding == FVM_GRAPHICS_TEXTURE_DXT5 && info->format != FVM_GRAPHICS_ATF_RAW_DXT5))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = entry;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_atf_image_private.h. */
FVM_Result fvm_atf_publish(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    const DeviceBuffer *entry, const unsigned char *pixels)
{
    FVM_Result result = device->backend.buffer_upload(device->state, entry->native,
        0, pixels, entry->texture.bytes);
    if (result == FVM_OK && device->target.colors && texture.token == device->target.texture.token)
    {
        device->target.colors_dirty = 1;
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_atf.h. */
FVM_API FVM_Result fvm_graphics_texture_upload_atf_image(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, const FVM_GraphicsAtfImage *image, size_t max_scratch_bytes)
{
    DeviceBuffer *entry;
    const unsigned char *pixels;
    unsigned char *copy;
    FVM_Result result;
    if (!image)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_atf_target(device, texture, &image->info, &entry);
    if (result != FVM_OK)
    {
        return result;
    }
    pixels = (const unsigned char *)(image + 1);
    if (entry->texture.levels == image->info.levels)
    {
        return fvm_atf_publish(device, texture, entry, pixels);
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
            memcpy(copy + (size_t)face * entry->texture.face_bytes,
                pixels + (size_t)face * face_bytes, face_bytes);
        }
        result = fvm_atf_publish(device, texture, entry, copy);
    }
    free(copy);
    return result;
}

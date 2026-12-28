/* Copyright (c) 2026 bhgv
 * EN: Rectangle texture allocation with immutable single-level metadata.
 * RU: Выделение прямоугольной текстуры с неизменяемым одним уровнем.
 */
#include "graphics_device_internal.h"


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_layout_rectangle(unsigned int width,
    unsigned int height, FVM_GraphicsTextureInfo *out)
{
    size_t bytes;
    if (!out || out->struct_size != sizeof(*out) || !width || !height ||
        width > FVM_GRAPHICS_TEXTURE_MAX_DIM || height > FVM_GRAPHICS_TEXTURE_MAX_DIM)
    {
        return FVM_INVALID_ARGUMENT;
    }
    bytes = (size_t)width * height * 4U;
    if (bytes > FVM_GRAPHICS_DEVICE_MAX_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out->width = width;
    out->height = height;
    out->faces = FVM_GRAPHICS_TEXTURE_2D;
    out->levels = 1U;
    out->face_bytes = bytes;
    out->bytes = bytes;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_create_rectangle(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, FVM_GraphicsHandle *out)
{
    FVM_GraphicsTextureInfo info;
    FVM_GraphicsHandle handle;
    DeviceBuffer *entry;
    FVM_Result result;
    if (!device || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->constrained_profile)
    {
        return FVM_UNSUPPORTED;
    }
    info.struct_size = sizeof(info);
    result = fvm_graphics_texture_layout_rectangle(width, height, &info);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_graphics_buffer_create(device, info.bytes, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    entry = fvm_graphics_device_lookup(device, handle);
    if (!entry)
    {
        return FVM_ERROR;
    }
    entry->texture = info;
    entry->encoding = FVM_GRAPHICS_TEXTURE_RGBA;
    entry->rectangle = 1;
    *out = handle;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_is_rectangle(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, int *out)
{
    const DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    if (!entry || !entry->native || !entry->texture.faces || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = entry->rectangle;
    return FVM_OK;
}

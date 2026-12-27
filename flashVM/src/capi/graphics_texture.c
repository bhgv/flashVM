/* Copyright (c) 2026 bhgv
 * EN: Compute bounded packed texture subresources on the shared token table.
 * No GL object or new provider ABI is required for storage and upload.
 * RU: Вычислять ограниченные подресурсы текстур в общей таблице токенов.
 * Хранилище и загрузка не требуют GL-объекта или нового ABI провайдера.
 */
#include "graphics_device_internal.h"
#include <stdlib.h>
#include <string.h>


/* EN: Return the legal face count or zero for an unknown topology.
 * RU: Вернуть допустимое число граней либо ноль для неизвестной топологии. */
static unsigned int texture_faces(FVM_GraphicsTextureKind kind)
{
    if (kind == FVM_GRAPHICS_TEXTURE_2D)
    {
        return 1U;
    }
    return kind == FVM_GRAPHICS_TEXTURE_CUBE ? FVM_GRAPHICS_TEXTURE_CUBE_FACES : 0U;
}


/* EN: Halve a nonzero dimension; minimum one pixel.
 * RU: Уменьшить ненулевую сторону вдвое; минимум один пиксель. */
static unsigned int next_side(unsigned int side)
{
    return side > 1U ? side / 2U : 1U;
}


/* EN: Compute one face's chain length and reject levels beyond 1x1.
 * All dimensions have already passed the device limit.
 * RU: Вычислить объём цепочки грани, отклонить уровни после 1x1.
 * Размеры уже проверены на предел устройства. */
static size_t chain_bytes(unsigned int width, unsigned int height, unsigned int levels)
{
    unsigned int level;
    size_t total = 0;
    for (level = 0; level < levels; ++level)
    {
        size_t bytes = (size_t)width * height * FVM_GRAPHICS_TEXTURE_PIXEL_BYTES;
        if (bytes > FVM_GRAPHICS_DEVICE_MAX_BYTES - total)
        {
            return 0;
        }
        total += bytes;
        if (width == 1U && height == 1U && level + 1U < levels)
        {
            return 0;
        }
        width = next_side(width);
        height = next_side(height);
    }
    return total;
}


/* EN: Borrow only a live resource with texture metadata.
 * RU: Заимствовать только живой ресурс с метаданными текстуры. */
static DeviceBuffer *texture_entry(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    return entry && entry->texture_kind ? entry : NULL;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_create(FVM_GraphicsDevice *device,
    FVM_GraphicsTextureKind kind, unsigned int width, unsigned int height,
    unsigned int levels, FVM_GraphicsHandle *out)
{
    const unsigned int faces = texture_faces(kind);
    size_t bytes;
    FVM_GraphicsHandle handle;
    DeviceBuffer *entry;
    FVM_Result result;
    if (!device || !out || !faces || !width || !height || !levels ||
        width > FVM_GRAPHICS_DEVICE_MAX_DIM || height > FVM_GRAPHICS_DEVICE_MAX_DIM ||
        (kind == FVM_GRAPHICS_TEXTURE_CUBE && width != height))
    {
        return FVM_INVALID_ARGUMENT;
    }
    bytes = chain_bytes(width, height, levels);
    if (!bytes || bytes > FVM_GRAPHICS_DEVICE_MAX_BYTES / faces)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_graphics_buffer_create(device, bytes * faces, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    entry = fvm_graphics_device_lookup(device, handle);
    if (!entry)
    {
        return FVM_ERROR;
    }
    entry->texture_kind = kind;
    entry->texture_width = width;
    entry->texture_height = height;
    entry->texture_levels = levels;
    *out = handle;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_info(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsTextureInfo *out)
{
    const DeviceBuffer *entry = texture_entry(device, handle);
    if (!entry || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    out->kind = entry->texture_kind;
    out->width = entry->texture_width;
    out->height = entry->texture_height;
    out->levels = entry->texture_levels;
    out->faces = texture_faces(entry->texture_kind);
    out->bytes = entry->bytes;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_level(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int mip,
    FVM_GraphicsTextureLevel *out)
{
    const DeviceBuffer *entry = texture_entry(device, handle);
    unsigned int faces;
    unsigned int width;
    unsigned int height;
    unsigned int level;
    size_t offset;
    if (!entry || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    faces = texture_faces(entry->texture_kind);
    if (face >= faces || mip >= entry->texture_levels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    width = entry->texture_width;
    height = entry->texture_height;
    offset = (entry->bytes / faces) * face;
    for (level = 0; level < mip; ++level)
    {
        offset += (size_t)width * height * FVM_GRAPHICS_TEXTURE_PIXEL_BYTES;
        width = next_side(width);
        height = next_side(height);
    }
    out->width = width;
    out->height = height;
    out->offset = offset;
    out->row_bytes = (size_t)width * FVM_GRAPHICS_TEXTURE_PIXEL_BYTES;
    out->bytes = out->row_bytes * height;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_upload_level(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int mip,
    const void *pixels, size_t stride, size_t bytes)
{
    FVM_GraphicsTextureLevel layout;
    FVM_Result result;
    unsigned char *packed;
    unsigned int row;
    const unsigned char *source = (const unsigned char *)pixels;
    layout.struct_size = sizeof(layout);
    result = fvm_graphics_texture_level(device, handle, face, mip, &layout);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!pixels || stride < layout.row_bytes ||
        (layout.height > 1U && stride > ((size_t)-1 - layout.row_bytes) / (layout.height - 1U)) ||
        bytes != (size_t)(layout.height - 1U) * stride + layout.row_bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (stride == layout.row_bytes || layout.height == 1U)
    {
        return fvm_graphics_buffer_upload(device, handle, layout.offset, pixels, layout.bytes);
    }
    /* EN: A single packed upload preserves the provider transaction boundary.
     * RU: Одна плотная загрузка сохраняет границу транзакции провайдера. */
    packed = (unsigned char *)malloc(layout.bytes);
    if (!packed)
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (row = 0; row < layout.height; ++row)
    {
        memcpy(packed + (size_t)row * layout.row_bytes, source + (size_t)row * stride, layout.row_bytes);
    }
    result = fvm_graphics_buffer_upload(device, handle, layout.offset, packed, layout.bytes);
    free(packed);
    return result;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_dispose(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle)
{
    return texture_entry(device, handle) ? fvm_graphics_buffer_dispose(device, handle) : FVM_INVALID_ARGUMENT;
}

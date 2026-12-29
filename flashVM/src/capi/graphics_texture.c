/* Copyright (c) 2026 bhgv
 * EN: Checked RGBA8 mip/cube staging in the common device storage table.
 * RU: Проверенная разметка RGBA8 mip/cube в общей таблице устройства.
 */
#include "graphics_streaming.h"
#include "graphics_half_private.h"

#define RGBA_BYTES 4U /* Packed R,G,B,A / Плотные R,G,B,A. */


/* EN: Return whether a side is a supported base-profile power of two.
 * RU: Проверить сторону на степень двойки в пределах базового профиля. */
static int valid_side(unsigned int side, unsigned int maximum)
{
    return side && side <= maximum && !(side & (side - 1U));
}


/* EN: Halve a nonzero mip side, clamping to one.
 * RU: Уменьшить вдвое ненулевую сторону, не ниже единицы. */
static unsigned int next_side(unsigned int side)
{
    return side > 1U ? side / 2U : 1U;
}


/* EN: Compute the bounded layout before allocation or provider calls, including
 * rectangular chains and six square cube faces. Publish only after validation.
 * RU: Вычислить ограниченную разметку до выделения и callback, включая
 * прямоугольные цепочки и шесть квадратных граней. Публикация после проверки. */
static FVM_Result layout(unsigned int width, unsigned int height,
    unsigned int faces, unsigned int levels, unsigned int maximum,
    unsigned int texel_bytes, FVM_GraphicsTextureInfo *out)
{
    unsigned int w = width;
    unsigned int h = height;
    unsigned int full = 1U;
    unsigned int i;
    size_t total = 0;
    size_t bytes;
    if (!valid_side(width, maximum) || !valid_side(height, maximum) ||
        (faces != FVM_GRAPHICS_TEXTURE_2D && faces != FVM_GRAPHICS_TEXTURE_CUBE) ||
        (faces == FVM_GRAPHICS_TEXTURE_CUBE && width != height))
    {
        return FVM_INVALID_ARGUMENT;
    }
    while (w > 1U || h > 1U)
    {
        w = next_side(w);
        h = next_side(h);
        ++full;
    }
    if (levels > full)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!levels)
    {
        levels = full;
    }
    w = width;
    h = height;
    for (i = 0; i < levels; ++i)
    {
        bytes = (size_t)w * h * texel_bytes;
        if (bytes > FVM_GRAPHICS_DEVICE_MAX_BYTES - total)
        {
            return FVM_INVALID_ARGUMENT;
        }
        total += bytes;
        w = next_side(w);
        h = next_side(h);
    }
    if (total > FVM_GRAPHICS_DEVICE_MAX_BYTES / faces)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out->struct_size = sizeof(*out);
    out->width = width;
    out->height = height;
    out->faces = faces;
    out->levels = levels;
    out->face_bytes = total;
    out->bytes = total * faces;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_layout(unsigned int width, unsigned int height,
    unsigned int faces, unsigned int levels, FVM_GraphicsTextureInfo *out)
{
    if (!out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return layout(width, height, faces, levels, FVM_GRAPHICS_TEXTURE_MAX_DIM, RGBA_BYTES, out);
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_layout_extended(unsigned int width,
    unsigned int height, unsigned int levels, int rectangle, FVM_GraphicsTextureInfo *out)
{
    size_t bytes;
    if (!out || out->struct_size != sizeof(*out) || (rectangle != 0 && rectangle != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!rectangle)
    {
        return layout(width, height, FVM_GRAPHICS_TEXTURE_2D, levels,
            FVM_GRAPHICS_TEXTURE_EXTENDED_MAX_DIM, RGBA_BYTES, out);
    }
    if (levels != 1U || !width || !height || width > FVM_GRAPHICS_TEXTURE_EXTENDED_MAX_DIM ||
        height > FVM_GRAPHICS_TEXTURE_EXTENDED_MAX_DIM)
    {
        return FVM_INVALID_ARGUMENT;
    }
    bytes = (size_t)width * height * RGBA_BYTES;
    out->width = width;
    out->height = height;
    out->faces = FVM_GRAPHICS_TEXTURE_2D;
    out->levels = 1U;
    out->face_bytes = bytes;
    out->bytes = bytes;
    return FVM_OK;
}


/* EN: Borrow only a live same-device texture, not an ordinary buffer.
 * RU: Заимствовать только живую текстуру своего устройства, не обычный буфер. */
static DeviceBuffer *texture_entry(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    return entry && entry->native && entry->texture.faces ? entry : NULL;
}


/* EN: Resolve one face-major mip span from validated immutable layout.
 * RU: Разрешить диапазон уровня выбранной грани по проверенной разметке. */
static FVM_Result level_layout(const DeviceBuffer *entry,
    unsigned int face, unsigned int level, FVM_GraphicsTextureLevel *out)
{
    const FVM_GraphicsTextureInfo *info = &entry->texture;
    const unsigned int texel_bytes = entry->encoding == FVM_GRAPHICS_TEXTURE_RGBA16F ? FVM_GRAPHICS_RGBA16F_BYTES : RGBA_BYTES;
    unsigned int w = info->width;
    unsigned int h = info->height;
    unsigned int i;
    size_t offset;
    if (face >= info->faces || level >= info->levels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    offset = (size_t)face * info->face_bytes;
    for (i = 0; i < level; ++i)
    {
        offset += (size_t)w * h * texel_bytes;
        w = next_side(w);
        h = next_side(h);
    }
    out->width = w;
    out->height = h;
    out->offset = offset;
    out->bytes = (size_t)w * h * texel_bytes;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_create(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int faces, unsigned int levels,
    FVM_GraphicsHandle *out)
{
    return fvm_graphics_texture_create_encoded(device, width, height, faces, levels,
        FVM_GRAPHICS_TEXTURE_RGBA, out);
}


/* EN: Publish immutable metadata only after checked allocation.
 * RU: Публиковать метаданные только после проверенного выделения. */
static FVM_Result create_layout(FVM_GraphicsDevice *device, FVM_GraphicsTextureInfo *info,
    FVM_GraphicsTextureEncoding encoding, int rectangle, FVM_GraphicsHandle *out)
{
    FVM_GraphicsHandle handle;
    DeviceBuffer *entry;
    FVM_Result result = fvm_graphics_buffer_create(device, info->bytes, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    entry = fvm_graphics_device_lookup(device, handle);
    if (!entry)
    {
        return FVM_ERROR;
    }
    entry->texture = *info;
    entry->encoding = encoding;
    entry->rectangle = rectangle;
    *out = handle;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_create_encoded(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int faces, unsigned int levels,
    FVM_GraphicsTextureEncoding encoding, FVM_GraphicsHandle *out)
{
    FVM_GraphicsTextureInfo info;
    FVM_Result result;
    if (!device || !out || (encoding != FVM_GRAPHICS_TEXTURE_RGBA &&
        encoding != FVM_GRAPHICS_TEXTURE_DXT1 && encoding != FVM_GRAPHICS_TEXTURE_DXT5 &&
        encoding != FVM_GRAPHICS_TEXTURE_RGBA16F))
    {
        return FVM_INVALID_ARGUMENT;
    }
    info.struct_size = sizeof(info);
    if (encoding == FVM_GRAPHICS_TEXTURE_RGBA16F)
    {
        if (!device->reference_multisample_cpu || device->constrained_profile)
        {
            return FVM_UNSUPPORTED;
        }
        result = fvm_graphics_texture_layout_half(width,height,faces,levels,&info);
    }
    else
    {
        result = fvm_graphics_texture_layout(width, height, faces, levels, &info);
    }
    return result == FVM_OK ? create_layout(device, &info, encoding, 0, out) : result;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_create_extended(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int levels, int rectangle,
    FVM_GraphicsHandle *out)
{
    FVM_GraphicsTextureInfo info;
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
    result = fvm_graphics_texture_layout_extended(width, height, levels, rectangle, &info);
    return result == FVM_OK ? create_layout(device, &info, FVM_GRAPHICS_TEXTURE_RGBA, rectangle, out) : result;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_encoding(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsTextureEncoding *out)
{
    const DeviceBuffer *entry = texture_entry(device, handle);
    if (!entry || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = entry->encoding;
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
    *out = entry->texture;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_level(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int level, FVM_GraphicsTextureLevel *out)
{
    const DeviceBuffer *entry = texture_entry(device, handle);
    if (!entry || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return level_layout(entry, face, level, out);
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_upload(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int level, const void *rgba, size_t bytes)
{
    DeviceBuffer *entry = texture_entry(device, handle);
    FVM_GraphicsTextureLevel span;
    FVM_Result result;
    if (!entry || !rgba || level_layout(entry, face, level, &span) != FVM_OK ||
        bytes != span.bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (entry->encoding != FVM_GRAPHICS_TEXTURE_RGBA)
    {
        return FVM_UNSUPPORTED;
    }
    result = device->backend.buffer_upload(device->state, entry->native, span.offset, rgba, bytes);
    if (result == FVM_OK)
    {
        fvm_graphics_streaming_uploaded(entry, face, level, 1U);
    }
    if (result == FVM_OK && level == 0U && device->target.colors &&
        handle.token == device->target.texture.token && face == device->target.face)
    {
        /* EN: Lazy expansion preserves uniform replacement without doing
         * unmetered per-sample work in uploads. A scoped draw repopulates it.
         * RU: Ленивое разворачивание исключает неучтённую работу upload;
         * scoped draw восстановит пробы. */
        device->target.colors_dirty = 1;
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_read(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int level, void *rgba, size_t bytes)
{
    DeviceBuffer *entry = texture_entry(device, handle);
    FVM_GraphicsTextureLevel span;
    if (!entry || !rgba || level_layout(entry, face, level, &span) != FVM_OK ||
        bytes != span.bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (entry->encoding == FVM_GRAPHICS_TEXTURE_RGBA16F || !device->geometry.buffer_read)
    {
        return FVM_UNSUPPORTED;
    }
    return device->geometry.buffer_read(device->state, entry->native, span.offset, rgba, bytes);
}


/* EN/RU: Contract/Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    DeviceBuffer *entry = texture_entry(device, handle);
    if (!entry)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_graphics_device_release_storage(device, entry);
    return FVM_OK;
}

#include "graphics_texture_half.inc"

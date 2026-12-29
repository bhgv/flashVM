/* Copyright (c) 2026 bhgv
 * [GC:] EN: Synchronous upload helpers included in stage3d_textures.cpp.
 * RU: Синхронная загрузка, включается в stage3d_textures.cpp.
 */
/* [GC:] EN: Upload one matching mip rectangle from a rooted live BitmapData.
 * FlashVM's writable BitmapData storage already uses straight RGBA8. Copy
 * that exact representation through the C API; the provider never retains it.
 * RU: Загрузить совпадающий уровень из удерживаемого живого BitmapData.
 * Изменяемое BitmapData FlashVM уже содержит straight RGBA8. Копировать
 * именно эти байты через C API; провайдер не удерживает указатель. */
FVM_Result upload_bitmap(FVM_Context *context, TextureResource &texture,
    const FVM_Value &source, unsigned int face, unsigned int mip,
    const FVM_GraphicsTextureLevel &level, FVM_ExecutionWorkScope &work)
{
    const FVM_BitmapState *bitmap = source.type == FVM_VALUE_OBJECT && source.object &&
        source.object->owner == context ? fvm_bitmap_pixels(source.object) : 0;
    if (!bitmap)
    {
        return raise_error(context, NativeTypeError, "Texture upload requires BitmapData", 1034);
    }
    if (bitmap->disposed || bitmap->deferred)
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    if (bitmap->width != level.width || bitmap->height != level.height ||
        bitmap->pixels.size() != (texture.half ? level.bytes / 2U : level.bytes))
    {
        return range_error(context);
    }
    const FVM_Result result = charge_byte_array(work, level.bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    if (texture.half)
    {
        Bytes packed;
        packed.resize(level.bytes);
        for (size_t offset = 0; offset < level.bytes; offset += FVM_GRAPHICS_RGBA16F_BYTES)
        {
            double channels[4];
            for (size_t lane = 0; lane < 4U; ++lane)
            {
                channels[lane] = bitmap->pixels[offset / 2U + lane] / 255.0;
            }
            const FVM_Result converted = fvm_graphics_half_write(&packed[offset], channels, 15U);
            if (converted != FVM_OK)
            {
                return context3d_result(context, converted);
            }
        }
        return context3d_result(context, fvm_graphics_texture_upload_half(texture.lease->device,
            texture.handle, face, mip, &packed[0], level.bytes));
    }
    return context3d_result(context, fvm_graphics_texture_upload(texture.lease->device,
        texture.handle, face, mip, &bitmap->pixels[0], level.bytes));
}


/* [GC:] EN: Snapshot BGRA8 or little-endian RGBA32F at an absolute offset,
 * convert to RGBA8 or RGBA16F, and upload. No ByteArray position/endian changes.
 * RU: Скопировать BGRA8 или RGBA32F little-endian с абсолютного смещения,
 * преобразовать в RGBA8 или RGBA16F и загрузить. Не менять position/endian. */
FVM_Result upload_bytes(FVM_Context *context, TextureResource &texture,
    const FVM_Value &source, size_t offset, unsigned int face, unsigned int mip,
    const FVM_GraphicsTextureLevel &level, FVM_ExecutionWorkScope &work)
{
    const ByteArray *bytes = byte_array(context, source);
    if (!bytes)
    {
        return raise_error(context, NativeTypeError, "Texture upload requires ByteArray", 1034);
    }
    Bytes rgba;
    if (texture.half && level.bytes > byte_array_limit(context) / 2U)
    {
        return range_error(context);
    }
    const size_t count = texture.half ? level.bytes * 2U : level.bytes;
    const FVM_Result result = snapshot_visible_byte_range(*bytes, work, offset, count,
        byte_array_limit(context), rgba);
    if (result == FVM_INVALID_ARGUMENT)
    {
        return range_error(context);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (texture.half)
    {
        const FVM_Result converted = fvm_graphics_half_pack_floats(&rgba[0], count);
        if (converted != FVM_OK)
        {
            return range_error(context);
        }
        return context3d_result(context, fvm_graphics_texture_upload_half(texture.lease->device,
            texture.handle, face, mip, &rgba[0], level.bytes));
    }
    for (size_t i = 0; i < rgba.size(); i += 4)
    {
        const unsigned char blue = rgba[i];
        rgba[i] = rgba[i + 2];
        rgba[i + 2] = blue;
    }
    return context3d_result(context, fvm_graphics_texture_upload(texture.lease->device,
        texture.handle, face, mip, &rgba[0], level.bytes));
}

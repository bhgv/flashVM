/* Copyright (c) 2026 bhgv
 * EN: Exact bounded binary16 level layout and transfer, included by texture.
 * RU: Точная ограниченная разметка и передача binary16, подключается texture.
 */


/* EN/RU: Contract/Договор — graphics_texture_half.h. */
FVM_API FVM_Result fvm_graphics_texture_layout_half(unsigned int width,
    unsigned int height, unsigned int faces, unsigned int levels,FVM_GraphicsTextureInfo *out)
{
    if (!out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return layout(width,height,faces,levels,FVM_GRAPHICS_TEXTURE_MAX_DIM,FVM_GRAPHICS_RGBA16F_BYTES,out);
}


/* EN: Resolve one live half texture, exact span and byte length. No callback.
 * RU: Разрешить живую half-текстуру, точный диапазон и размер. Без callback. */
static FVM_Result half_span(FVM_GraphicsDevice *device,FVM_GraphicsHandle handle,
    unsigned int face,unsigned int level,size_t bytes,DeviceBuffer **out,FVM_GraphicsTextureLevel *span)
{
    DeviceBuffer *entry = texture_entry(device,handle);
    if (!entry || entry->encoding != FVM_GRAPHICS_TEXTURE_RGBA16F ||
        !device->reference_multisample_cpu || level_layout(entry,face,level,span) != FVM_OK ||
        bytes != span->bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = entry;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_texture_half.h. */
FVM_API FVM_Result fvm_graphics_texture_upload_half(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture,unsigned int face,unsigned int level,const void *rgba16f,size_t bytes)
{
    DeviceBuffer *entry;
    FVM_GraphicsTextureLevel span;
    FVM_Result status = half_span(device,texture,face,level,bytes,&entry,&span);
    if (status != FVM_OK || !fvm_graphics_half_finite((const unsigned char *)rgba16f,bytes))
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = device->backend.buffer_upload(device->state,entry->native,span.offset,rgba16f,bytes);
    if (status == FVM_OK)
    {
        fvm_graphics_streaming_uploaded(entry,face,level,1U);
        if (!level && device->target.colors && texture.token == device->target.texture.token &&
            face == device->target.face)
        {
            device->target.colors_dirty = 1;
        }
    }
    return status;
}


/* EN/RU: Contract/Договор — graphics_texture_half.h. */
FVM_API FVM_Result fvm_graphics_texture_read_half(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture,unsigned int face,unsigned int level,void *rgba16f,size_t bytes)
{
    DeviceBuffer *entry;
    FVM_GraphicsTextureLevel span;
    FVM_Result status = half_span(device,texture,face,level,bytes,&entry,&span);
    if (status != FVM_OK || !rgba16f)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return device->geometry.buffer_read(device->state,entry->native,span.offset,rgba16f,bytes);
}

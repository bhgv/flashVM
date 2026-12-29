/* Copyright (c) 2026 bhgv
 * EN: CPU secondary attachments. Included by graphics_target.c.
 * RU: Дополнительные цели CPU. Подключается из graphics_target.c.
 */


/* EN/RU: Contract/Договор — graphics_target_private.h. */
int fvm_graphics_target_contains(const FVM_GraphicsDevice *device, unsigned long token)
{
    unsigned int i;
    if (!token)
    {
        return 0;
    }
    if (device->target.texture.token == token)
    {
        return 1;
    }
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U; ++i)
    {
        if (device->target.aux[i].texture.token == token)
        {
            return 1;
        }
    }
    return 0;
}


/* EN/RU: Contract/Договор — graphics_target_private.h. */
void fvm_graphics_target_uploaded(FVM_GraphicsDevice *device, unsigned long token,
    unsigned int face, int all_faces)
{
    FvmTextureTarget *target = &device->target;
    unsigned int i;
    if (target->colors && target->texture.token == token && (all_faces || target->face == face))
    {
        target->colors_dirty = 1;
    }
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U; ++i)
    {
        FvmAuxColor *aux = target->aux + i;
        if (aux->colors && aux->texture.token == token && (all_faces || aux->face == face))
        {
            aux->dirty = 1;
        }
    }
}


/* EN/RU: Contract/Договор — graphics_target_private.h. */
FVM_Result fvm_graphics_target_attach_color(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle texture, unsigned int face,
    unsigned int samples, int depth)
{
    FvmAuxColor next;
    FvmTextureTarget *target;
    FvmAuxColor *previous;
    DeviceBuffer *entry;
    unsigned long retained;
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    target = &device->target;
    if (!slot || slot >= FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS || !target->texture.token ||
        target->sample_count != samples || (target->depth != NULL) != depth)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!device->reference_multisample_cpu || device->constrained_profile || device->standard_constrained)
    {
        return FVM_UNSUPPORTED;
    }
    previous = target->aux + slot - 1U;
    if (previous->texture.token != texture.token && fvm_graphics_target_contains(device, texture.token))
    {
        return FVM_INVALID_ARGUMENT;
    }
    memset(&next, 0, sizeof(next));
    next.span.struct_size = sizeof(next.span);
    result = fvm_graphics_texture_level(device, texture, face, 0, &next.span);
    if (result != FVM_OK)
    {
        return result;
    }
    entry = fvm_graphics_device_lookup(device, texture);
    if (!entry || !entry->native || entry->streaming_level ||
        (entry->encoding != FVM_GRAPHICS_TEXTURE_RGBA && entry->encoding != FVM_GRAPHICS_TEXTURE_RGBA16F) ||
        next.span.width != target->span.width || next.span.height != target->span.height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    next.texture = texture;
    next.face = face;
    next.bytes = samples > FVM_GRAPHICS_REFERENCE_SAMPLE_1 ? next.span.bytes * samples : 0U;
    retained = device->info.used_bytes - (unsigned long)previous->bytes;
    if (next.bytes > device->config.byte_limit - retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (next.bytes)
    {
        next.colors = (unsigned char *)malloc(next.bytes);
        if (!next.colors)
        {
            return FVM_OUT_OF_MEMORY;
        }
        next.dirty = 1;
    }
    target->aux_bytes = target->aux_bytes - previous->bytes + next.bytes;
    target->aux_mask |= 1U << slot;
    device->info.used_bytes = retained + (unsigned long)next.bytes;
    free(previous->colors);
    *previous = next;
    return FVM_OK;
}


/* EN: Preflight all CPU output spans and both color representations before
 * writing. No provider call or allocation can fail after the first write.
 * RU: Проверить все диапазоны CPU и оба представления цвета до записи.
 * После начала записи нет вызовов провайдера и выделений с возможным отказом. */
static FVM_Result clear_mrt(FVM_GraphicsDevice *device, FVM_RasterColor color)
{
    FvmTextureTarget *target = &device->target;
    DeviceBuffer *entries[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS];
    unsigned char rgba[4];
    unsigned char half[FVM_GRAPHICS_RGBA16F_BYTES];
    double lanes[4];
    unsigned int i;
    rgba[0] = color.r;
    rgba[1] = color.g;
    rgba[2] = color.b;
    rgba[3] = color.a;
    for (i = 0; i < 4U; ++i)
    {
        lanes[i] = rgba[i] / 255.0;
    }
    memset(half, 0, sizeof(half));
    if (fvm_graphics_half_write(half, lanes, FVM_GRAPHICS_WRITE_ALL) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++i)
    {
        const FvmAuxColor *aux = i ? &target->aux[i - 1U] : NULL;
        const FVM_GraphicsTextureLevel *span = aux ? &aux->span : &target->span;
        FVM_GraphicsHandle handle = aux ? aux->texture : target->texture;
        DeviceBuffer *entry = handle.token ? fvm_graphics_device_lookup(device, handle) : NULL;
        if (handle.token && (!entry || !entry->native || span->offset > entry->bytes ||
            span->bytes > entry->bytes - span->offset))
        {
            return FVM_INVALID_ARGUMENT;
        }
        entries[i] = entry;
    }
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++i)
    {
        DeviceBuffer *entry = entries[i];
        if (entry)
        {
            const FvmAuxColor *aux = i ? &target->aux[i - 1U] : NULL;
            const FVM_GraphicsTextureLevel *span = aux ? &aux->span : &target->span;
            const unsigned int face = aux ? aux->face : target->face;
            unsigned char *pixels = (unsigned char *)entry->native + span->offset;
            const int wide = entry->encoding == FVM_GRAPHICS_TEXTURE_RGBA16F;
            const size_t stride = wide ? sizeof(half) : sizeof(rgba);
            size_t offset;
            for (offset = 0; offset < span->bytes; offset += stride)
            {
                memcpy(pixels + offset, wide ? half : rgba, stride);
            }
            fvm_graphics_streaming_uploaded(entry, face, 0, 1U);
            fvm_graphics_target_uploaded(device, entry->token, face, 0);
        }
    }
    return FVM_OK;
}

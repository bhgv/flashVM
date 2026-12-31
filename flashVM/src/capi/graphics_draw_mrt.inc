/* Copyright (c) 2026 bhgv
 * EN: Reference multi-target transaction with optional GLES; publication uses infallible copies.
 * RU: Транзакция нескольких целей с возможным GLES; публикация копиями без отказа.
 */
#include "flashvm/graphics_render_mrt_ex.h"
#include "graphics_streaming.h"
#include "graphics_depth_private.h"

typedef struct MrtStorage
{
    DeviceBuffer *entry; /* Validated CPU buffer / Проверенный CPU-буфер. */
    FVM_GraphicsTextureLevel span; /* Selected range / Выбранный диапазон. */
    unsigned char *scratch; /* Original and raster result / Исходный и итоговый цвет. */
    unsigned char *resolved; /* Private MSAA result / Итог MSAA. */
    size_t sample_bytes;     /* Full sample storage / Размер всех проб. */
} MrtStorage;

#include "graphics_mrt_samples.inc"


/* EN: Resolve exact selected levels, forbid duplicate objects and mixed sizes.
 * RU: Разрешить выбранные уровни, запретить дубли объектов и разные размеры. */
static FVM_Result mrt_targets(FVM_GraphicsDevice *device, const FVM_GraphicsMrtAttachments2 *attachments,
    MrtStorage *storage, unsigned long *tokens, unsigned int *mask)
{
    unsigned int i, j;
    FVM_Result status;
    *mask = 0;
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++i)
    {
        const FVM_GraphicsMrtAttachment *a = attachments->color + i;
        MrtStorage *s = storage + i;
        tokens[i] = a->texture.token;
        if (!a->texture.token && !a->texture.owner)
        {
            if (!i || a->level || a->face)
            {
                return FVM_INVALID_ARGUMENT;
            }
            continue;
        }
        for (j = 0; j < i; ++j)
        {
            if (tokens[j] == tokens[i])
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        s->span.struct_size = sizeof(s->span);
        status = fvm_graphics_texture_level(device, a->texture, a->face, a->level, &s->span);
        if (status != FVM_OK)
        {
            return status;
        }
        s->entry = fvm_graphics_device_lookup(device, a->texture);
        if (!s->entry || !s->entry->native || s->span.offset > s->entry->bytes ||
            s->span.bytes > s->entry->bytes - s->span.offset)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (s->entry->encoding != FVM_GRAPHICS_TEXTURE_RGBA &&
            s->entry->encoding != FVM_GRAPHICS_TEXTURE_RGBA16F)
        {
            return FVM_UNSUPPORTED;
        }
        if (s->span.width != storage[0].span.width || s->span.height != storage[0].span.height)
        {
            return FVM_INVALID_ARGUMENT;
        }
        *mask |= 1U << i;
    }
    return FVM_OK;
}


/* EN: Allocate all private copies after complete preflight and work checks.
 * Publish by direct CPU memory copies, not fallible provider callbacks.
 * RU: Выделить частные копии после проверок и учёта. Публиковать прямыми
 * копиями CPU, а не потенциально отказывающими callback провайдера. */
static FVM_Result mrt_transaction(FvmDrawTarget *target, MrtStorage *storage,
    const FVM_GraphicsMrtAttachments2 *attachments, FVM_GraphicsHandle indices,
    size_t first_index, size_t count, void *depth, size_t depth_bytes)
{
    unsigned int i;
    FVM_Result status = FVM_OK;
    target->depth = NULL;
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS && status == FVM_OK; ++i)
    {
        if (storage[i].entry)
        {
            if (storage[i].entry->encoding == FVM_GRAPHICS_TEXTURE_RGBA16F)
            {
                target->half_color_mask |= 1U << i;
            }
            status = fvm_draw_charge_copies(target, storage[i].sample_bytes, !i ? depth_bytes : 0U);
            if (status == FVM_OK && target->sample_count > FVM_GRAPHICS_REFERENCE_SAMPLE_1)
            {
                status = fvm_draw_charge_copies(target, storage[i].span.bytes, 0);
            }
        }
    }
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS && status == FVM_OK; ++i)
    {
        MrtStorage *s = storage + i;
        if (s->entry)
        {
            status = mrt_import(target, s, i);
        }
    }
    if (status == FVM_OK && depth)
    {
        target->depth = (unsigned char *)malloc(depth_bytes);
        if (!target->depth)
        {
            status = FVM_OUT_OF_MEMORY;
        }
        else
        {
            memcpy(target->depth, depth, depth_bytes);
        }
    }
    if (status == FVM_OK)
    {
        status = fvm_draw_triangles_scratch(target, indices, first_index, count);
    }
    if (status == FVM_OK && target->sample_count > FVM_GRAPHICS_REFERENCE_SAMPLE_1)
    {
        status = mrt_resolve(target, storage);
    }
    if (status == FVM_OK)
    {
        for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++i)
        {
            MrtStorage *s = storage + i;
            if (s->entry)
            {
                memcpy((unsigned char *)s->entry->native + s->span.offset,
                    s->resolved ? s->resolved : s->scratch, s->span.bytes);
                if (target->mrt && target->mrt->color[i].samples)
                {
                    memcpy(target->mrt->color[i].samples, s->scratch, s->sample_bytes);
                }
                fvm_graphics_streaming_uploaded(s->entry, attachments->color[i].face,
                    attachments->color[i].level, 1U);
            }
        }
        if (depth)
        {
            memcpy(depth, target->depth, depth_bytes);
        }
    }
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++i)
    {
        free(storage[i].scratch);
        free(storage[i].resolved);
    }
    free(target->depth);
    return status;
}


/* EN/RU: Contract/Договор — graphics_render_mrt.h. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_mrt2(FVM_GraphicsDevice *device,
    const FVM_GraphicsMrtAttachments2 *attachments, FVM_GraphicsHandle indices,
    size_t first_index, size_t count, const FVM_GraphicsPipelineState *pipeline,
    const FVM_GraphicsStencilState *stencil, void *depth, size_t depth_bytes,
    FVM_GraphicsDrawWork work, void *work_state)
{
    return fvm_graphics_device_draw_triangles_mrt_ex(device, attachments, NULL, indices,
        first_index, count, pipeline, stencil, depth, depth_bytes, work, work_state);
}


/* EN: Shared transaction for an explicitly supplied set or the current
 * device scope. Only the internal path may draw with an active scope.
 * RU: Общая транзакция для явных целей или текущей области устройства.
 * Только внутренний путь может рисовать при активной области. */
static FVM_Result draw_mrt(FVM_GraphicsDevice *device,
    const FVM_GraphicsMrtAttachments2 *attachments, const FVM_GraphicsMrtOptions *options,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, const FVM_GraphicsStencilState *stencil,
    void *depth, size_t depth_bytes, FVM_GraphicsDrawWork work, void *work_state, int scoped)
{
    unsigned int samples = FVM_GRAPHICS_REFERENCE_SAMPLE_1;
    FvmDrawTarget target;
    MrtStorage storage[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS];
    unsigned long tokens[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS];
    unsigned int mask;
    FVM_Result status;
    if (!device || !attachments || attachments->struct_size != sizeof(*attachments))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (!device->reference_multisample_cpu || device->constrained_profile || (!scoped && device->target.texture.token))
    {
        return FVM_UNSUPPORTED;
    }
    if (options)
    {
        if (options->struct_size != sizeof(*options) || !fvm_graphics_multisample_valid(options->samples))
        {
            return FVM_INVALID_ARGUMENT;
        }
        samples = options->samples;
    }
    memset(storage, 0, sizeof(storage));
    status = mrt_targets(device, attachments, storage, tokens, &mask);
    if (status != FVM_OK)
    {
        return status;
    }
    if ((depth && depth_bytes != (size_t)storage[0].span.width * storage[0].span.height * samples * FVM_DRAW_DEPTH_STRIDE) || (!depth && depth_bytes) ||
        (stencil && (!depth || !valid_stencil(stencil))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = mrt_options(storage, mask, options, depth_bytes);
    if (status != FVM_OK)
    {
        return status;
    }
    target.width = storage[0].span.width;
    target.height = storage[0].span.height;
    if (pipeline)
    {
        if (!fvm_graphics_pipeline_valid(target.width, target.height, pipeline))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!depth && (pipeline->depth_test || pipeline->depth_write))
        {
            return FVM_UNSUPPORTED;
        }
        target.state = *pipeline;
    }
    else
    {
        status = fvm_graphics_pipeline_init(&target.state, target.width, target.height);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (stencil)
    {
        target.stencil = *stencil;
    }
    else
    {
        fvm_draw_stencil_reset(&target.stencil);
    }
    status = fvm_draw_validate_indices(device, indices, first_index, count);
    if (status == FVM_OK && count)
    {
        status = fvm_draw_prepare_targets(&target, device, count, tokens,
            FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS, mask, work, work_state);
        if (status == FVM_OK)
        {
            target.sample_count = samples;
            target.mrt = options;
            status = mrt_transaction(&target, storage, attachments, indices, first_index,
                count, depth, depth_bytes);
        }
    }
    return status;
}


/* EN/RU: Contract/Договор — graphics_render_mrt_ex.h. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_mrt_ex(FVM_GraphicsDevice *device,
    const FVM_GraphicsMrtAttachments2 *attachments, const FVM_GraphicsMrtOptions *options,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, const FVM_GraphicsStencilState *stencil,
    void *depth, size_t depth_bytes, FVM_GraphicsDrawWork work, void *work_state)
{
    return draw_mrt(device, attachments, options, indices, first_index, count, pipeline,
        stencil, depth, depth_bytes, work, work_state, 0);
}


/* EN/RU: Contract/Договор — graphics_draw_private.h. */
FVM_Result fvm_draw_scoped_mrt(FVM_GraphicsDevice *device, FVM_GraphicsHandle indices,
    size_t first, size_t count, FVM_GraphicsDrawWork work, void *work_state)
{
    FvmTextureTarget *target = &device->target;
    FVM_GraphicsMrtAttachments2 attachments;
    FVM_GraphicsMrtOptions options;
    unsigned int i;
    FVM_Result result;
    memset(&attachments, 0, sizeof(attachments));
    memset(&options, 0, sizeof(options));
    attachments.struct_size = sizeof(attachments);
    options.struct_size = sizeof(options);
    options.samples = target->sample_count;
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++i)
    {
        const FvmAuxColor *aux = i ? &target->aux[i - 1U] : NULL;
        FVM_GraphicsMrtColor *color = options.color + i;
        attachments.color[i].texture = aux ? aux->texture : target->texture;
        attachments.color[i].face = aux ? aux->face : target->face;
        color->samples = aux ? aux->colors : target->colors;
        color->sample_bytes = aux ? aux->bytes : target->color_bytes;
        color->load_samples = color->samples && !(aux ? aux->dirty : target->colors_dirty);
    }
    result = draw_mrt(device, &attachments, &options, indices, first, count, &target->pipeline,
        target->depth ? &target->stencil : NULL, target->depth, target->depth_bytes, work, work_state, 1);
    if (result == FVM_OK && count)
    {
        target->colors_dirty = 0;
        for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U; ++i)
        {
            target->aux[i].dirty = 0;
        }
    }
    return result;
}

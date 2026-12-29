/* Copyright (c) 2026 bhgv
 * EN: One-shot reference render-to-texture using the existing rasterizer.
 * RU: Разовый эталонный вывод в текстуру общим растеризатором.
 */
#include "graphics_draw_private.h"
#include "graphics_multisample_private.h"
#include "flashvm/graphics_render_texture_depth.h"
#include "graphics_stencil_private.h"
#include "graphics_half_private.h"
#include "graphics_depth_private.h"
#include <stdlib.h>
#include <string.h>


/* EN: Validate a complete explicit stencil face before raster work.
 * RU: Проверить всё явное состояние грани stencil до растеризации. */
static int valid_face(const FVM_GraphicsStencilFaceState *face)
{
    return (unsigned int)face->compare <= FVM_GRAPHICS_COMPARE_ALWAYS &&
        (unsigned int)face->both_pass <= FVM_GRAPHICS_STENCIL_DECREMENT_WRAP &&
        (unsigned int)face->depth_fail <= FVM_GRAPHICS_STENCIL_DECREMENT_WRAP &&
        (unsigned int)face->stencil_fail <= FVM_GRAPHICS_STENCIL_DECREMENT_WRAP;
}


/* EN: Validate exact explicit stencil snapshot with byte masks.
 * RU: Проверить точный снимок stencil с байтовыми масками. */
static int valid_stencil(const FVM_GraphicsStencilState *state)
{
    return state->struct_size == sizeof(*state) &&
        state->reference <= FVM_GRAPHICS_STENCIL_MASK &&
        state->read_mask <= FVM_GRAPHICS_STENCIL_MASK &&
        state->write_mask <= FVM_GRAPHICS_STENCIL_MASK &&
        valid_face(&state->front) && valid_face(&state->back);
}


/* EN: Common bounded one-shot transaction. Optional depth belongs to caller;
 * no provider or caller state changes until all triangles have completed.
 * RU: Общая ограниченная транзакция. Необязательная D24S8 принадлежит
 * вызывающему; состояние не меняется до обработки всех треугольников. */
static FVM_Result render_texture(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, const FVM_GraphicsStencilState *stencil,
    void *depth, size_t depth_bytes, FVM_GraphicsDrawWork work, void *work_state)
{
    FVM_GraphicsTextureLevel span;
    FVM_GraphicsTextureEncoding encoding;
    FvmDrawTarget target;
    FVM_Result result;
    if (!device)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    span.struct_size = sizeof(span);
    result = fvm_graphics_texture_level(device, texture, face, level, &span);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_graphics_texture_encoding(device, texture, &encoding);
    if (result != FVM_OK)
    {
        return result;
    }
    if (encoding != FVM_GRAPHICS_TEXTURE_RGBA && encoding != FVM_GRAPHICS_TEXTURE_RGBA16F)
    {
        return FVM_UNSUPPORTED;
    }
    if ((depth && depth_bytes != (size_t)span.width * span.height * FVM_DRAW_DEPTH_STRIDE) || (!depth && depth_bytes) ||
        (stencil && (!depth || !valid_stencil(stencil))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_draw_validate_indices(device, indices, first_index, count);
    if (result != FVM_OK)
    {
        return result;
    }
    if (pipeline)
    {
        if (!fvm_graphics_pipeline_valid(span.width, span.height, pipeline))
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
        result = fvm_graphics_pipeline_init(&target.state, span.width, span.height);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (!count)
    {
        return FVM_OK;
    }
    result = fvm_draw_prepare(&target, device, count, texture.token, work, work_state);
    if (result != FVM_OK)
    {
        return result;
    }
    target.half_color_mask = encoding == FVM_GRAPHICS_TEXTURE_RGBA16F ? 1U : 0U;
    target.width = span.width;
    target.height = span.height;
    target.depth = NULL;
    if (stencil)
    {
        target.stencil = *stencil;
    }
    else
    {
        fvm_draw_stencil_reset(&target.stencil);
    }
    result = fvm_draw_charge_copies(&target, span.bytes, depth_bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    /* EN: The selected mip already occupies the retained texture budget.
     * Allocate only one bounded transient color copy; provider upload must
     * preserve prior contents on error. No mutable provider pointers escape.
     * RU: Mip уже учтён в удерживаемом бюджете. Одна временная копия цвета;
     * callback upload при ошибке обязан сохранить прежнее содержимое. */
    target.pixels = (unsigned char *)malloc(span.bytes);
    if (!target.pixels)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (depth)
    {
        target.depth = (unsigned char *)malloc(depth_bytes);
        if (!target.depth)
        {
            free(target.pixels);
            return FVM_OUT_OF_MEMORY;
        }
        memcpy(target.depth, depth, depth_bytes);
    }
    result = target.half_color_mask ?
        fvm_graphics_texture_read_half(device, texture, face, level, target.pixels, span.bytes) :
        fvm_graphics_texture_read(device, texture, face, level, target.pixels, span.bytes);
    if (result == FVM_OK)
    {
        result = fvm_draw_triangles_scratch(&target, indices, first_index, count);
    }
    if (result == FVM_OK)
    {
        result = target.half_color_mask ?
            fvm_graphics_texture_upload_half(device, texture, face, level, target.pixels, span.bytes) :
            fvm_graphics_texture_upload(device, texture, face, level, target.pixels, span.bytes);
    }
    if (result == FVM_OK && depth)
    {
        memcpy(depth, target.depth, depth_bytes);
    }
    free(target.depth);
    free(target.pixels);
    return result;
}


/* EN/RU: Contract/Договор — graphics_draw.h. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_to_texture(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, FVM_GraphicsDrawWork work, void *work_state)
{
    return render_texture(device, texture, face, level, indices, first_index, count,
        pipeline, NULL, NULL, 0, work, work_state);
}


/* EN/RU: Contract/Договор — graphics_render_texture_depth.h. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_to_texture_depth(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, const FVM_GraphicsStencilState *stencil,
    void *depth, size_t depth_bytes, FVM_GraphicsDrawWork work, void *work_state)
{
    if (!depth)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return render_texture(device, texture, face, level, indices, first_index, count,
        pipeline, stencil, depth, depth_bytes, work, work_state);
}

/* EN/RU: Contract/Договор — graphics_draw_private.h. */
FVM_Result fvm_draw_multisample_texture(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first, size_t count,
    FVM_GraphicsDrawWork work, void *work_state)
{
    FvmTextureTarget *selected = &device->target;
    FvmDrawTarget target;
    unsigned char *resolved;
    const size_t stride = selected->half_color ? FVM_GRAPHICS_RGBA16F_BYTES : FVM_REFERENCE_RGBA_BYTES;
    const size_t pixels = selected->span.bytes / stride;
    const size_t sample_units = selected->color_bytes / stride;
    FVM_Result result = fvm_draw_validate_indices(device, indices, first, count);
    if (result != FVM_OK || !count)
    {
        return result;
    }
    if (!selected->depth && (selected->pipeline.depth_test || selected->pipeline.depth_write ||
        fvm_draw_stencil_active(&selected->stencil.front) || fvm_draw_stencil_active(&selected->stencil.back)))
    {
        return FVM_UNSUPPORTED;
    }
    result = fvm_draw_prepare(&target, device, count, selected->texture.token, work, work_state);
    if (result != FVM_OK)
    {
        return result;
    }
    target.half_color_mask = selected->half_color ? 1U : 0U;
    target.width = selected->span.width;
    target.height = selected->span.height;
    target.sample_count = selected->sample_count;
    target.state = selected->pipeline;
    target.stencil = selected->stencil;
    target.depth = NULL;
    result = fvm_draw_charge_copies(&target, selected->color_bytes + selected->span.bytes,
        selected->depth_bytes);
    if (result == FVM_OK && selected->colors_dirty && work)
    {
        result = work(work_state, sample_units);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    target.pixels = (unsigned char *)malloc(selected->color_bytes);
    resolved = (unsigned char *)malloc(selected->span.bytes);
    if (selected->depth_bytes)
    {
        target.depth = (unsigned char *)malloc(selected->depth_bytes);
    }
    if (!target.pixels || !resolved || (selected->depth_bytes && !target.depth))
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result == FVM_OK && selected->depth_bytes)
    {
        memcpy(target.depth, selected->depth, selected->depth_bytes);
    }
    if (result == FVM_OK && selected->colors_dirty)
    {
        /* EN: New scope or upload: read only the resolved prefix, expand
         * backwards in private memory. A failure leaves the dirty flag set.
         * RU: Новая область или upload: читать разрешённое начало, разворачивать
         * в обратном порядке в закрытой памяти. При ошибке dirty остаётся. */
        result = selected->half_color ?
            fvm_graphics_texture_read_half(device, selected->texture, selected->face, 0, target.pixels, selected->span.bytes) :
            fvm_graphics_texture_read(device, selected->texture, selected->face, 0, target.pixels, selected->span.bytes);
        if (result == FVM_OK)
        {
            fvm_graphics_multisample_expand(target.pixels, pixels, selected->sample_count, stride);
        }
    }
    else if (result == FVM_OK)
    {
        memcpy(target.pixels, selected->colors, selected->color_bytes);
    }
    if (result == FVM_OK)
    {
        result = fvm_draw_triangles_scratch(&target, indices, first, count);
    }
    if (result == FVM_OK && work)
    {
        result = work(work_state, sample_units);
    }
    if (result == FVM_OK && selected->half_color)
    {
        result = fvm_graphics_multisample_resolve_half(target.pixels, resolved, pixels, selected->sample_count);
        if (result == FVM_OK)
        {
            result = fvm_graphics_texture_upload_half(device, selected->texture, selected->face, 0,
                resolved, selected->span.bytes);
        }
    }
    else if (result == FVM_OK)
    {
        fvm_graphics_multisample_resolve(target.pixels, resolved, pixels, selected->sample_count);
        result = fvm_graphics_texture_upload(device, selected->texture, selected->face, 0,
            resolved, selected->span.bytes);
    }
    if (result == FVM_OK)
    {
        /* EN: The CPU upload published the resolved image. Commit all retained
         * samples without allocation; the public upload's dirty bit is cleared.
         * RU: CPU upload опубликовал разрешённую картинку; сохранить пробы
         * без выделения и снять dirty, выставленный общим upload. */
        memcpy(selected->colors, target.pixels, selected->color_bytes);
        selected->colors_dirty = 0;
        if (selected->depth_bytes)
        {
            memcpy(selected->depth, target.depth, selected->depth_bytes);
        }
    }
    free(target.depth);
    free(resolved);
    free(target.pixels);
    return result;
}

#include "graphics_draw_mrt.inc"

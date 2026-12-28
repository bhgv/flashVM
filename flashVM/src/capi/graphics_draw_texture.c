/* Copyright (c) 2026 bhgv
 * EN: One-shot reference render-to-texture using the existing rasterizer.
 * RU: Разовый эталонный вывод в текстуру общим растеризатором.
 */
#include "graphics_draw_private.h"
#include "flashvm/graphics_render_texture_depth.h"
#include "graphics_stencil_private.h"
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
    if ((depth && depth_bytes != span.bytes) || (!depth && depth_bytes) ||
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
    target.width = span.width;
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
    result = fvm_graphics_texture_read(device, texture, face, level, target.pixels, span.bytes);
    if (result == FVM_OK)
    {
        result = fvm_draw_triangles_scratch(&target, indices, first_index, count);
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_texture_upload(device, texture, face, level, target.pixels, span.bytes);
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

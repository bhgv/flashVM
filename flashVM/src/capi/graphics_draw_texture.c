/* Copyright (c) 2026 bhgv
 * EN: One-shot reference render-to-texture using the existing rasterizer.
 * RU: Разовый эталонный вывод в текстуру общим растеризатором.
 */
#include "graphics_draw_private.h"
#include "graphics_stencil_private.h"
#include <stdlib.h>


/* EN/RU: Contract/Договор — graphics_draw.h. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_to_texture(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, FVM_GraphicsDrawWork work, void *work_state)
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
        if (pipeline->depth_test || pipeline->depth_write)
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
    fvm_draw_stencil_reset(&target.stencil);
    result = fvm_draw_charge_copies(&target, span.bytes, 0);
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
    result = fvm_graphics_texture_read(device, texture, face, level, target.pixels, span.bytes);
    if (result == FVM_OK)
    {
        result = fvm_draw_triangles_scratch(&target, indices, first_index, count);
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_texture_upload(device, texture, face, level, target.pixels, span.bytes);
    }
    free(target.pixels);
    return result;
}

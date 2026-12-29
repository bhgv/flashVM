/* Copyright (c) 2026 bhgv
 * EN: Scoped reference texture target with transactional color and depth.
 * RU: Область эталонной текстуры с транзакционными цветом и глубиной.
 */
#include "flashvm/graphics_target.h"
#include "graphics_target_private.h"
#include "graphics_depth_private.h"
#include "graphics_half_private.h"
#include "graphics_multisample_private.h"
#include "flashvm/graphics_multisample.h"
#include "graphics_stencil_private.h"
#include "graphics_streaming.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: Contract/Договор — graphics_target_private.h. */
void fvm_graphics_target_size(const FVM_GraphicsDevice *device, unsigned int *width,
    unsigned int *height)
{
    *width = device->target.texture.token ? device->target.span.width : device->info.width;
    *height = device->target.texture.token ? device->target.span.height : device->info.height;
}


/* EN/RU: Contract/Договор — graphics_target_private.h. */
unsigned char *fvm_graphics_target_depth(const FVM_GraphicsDevice *device, size_t *bytes)
{
    *bytes = device->target.texture.token ? device->target.depth_bytes : (size_t)device->depth_bytes;
    return device->target.texture.token ? device->target.depth : device->reference_depth;
}


/* EN/RU: Contract/Договор — graphics_target_private.h. */
FVM_GraphicsStencilState *fvm_graphics_target_stencil(FVM_GraphicsDevice *device)
{
    return device->target.texture.token ? &device->target.stencil : &device->stencil_state;
}


/* EN/RU: Contract/Договор — graphics_target_private.h. */
void fvm_graphics_target_drop(FVM_GraphicsDevice *device)
{
    unsigned int i;
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U; ++i)
    {
        free(device->target.aux[i].colors);
    }
    free(device->target.depth);
    free(device->target.colors);
    device->info.used_bytes -= (unsigned long)device->target.depth_bytes +
        (unsigned long)device->target.color_bytes + (unsigned long)device->target.aux_bytes;
    memset(&device->target, 0, sizeof(device->target));
}


#include "graphics_target_mrt.inc"


/* EN/RU: Contract/Договор — graphics_target.h. */
FVM_API FVM_Result fvm_graphics_device_render_size(const FVM_GraphicsDevice *device,
    unsigned int *width, unsigned int *height)
{
    FVM_Result result;
    if (!width || !height || width == height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_graphics_device_ready_surface(device);
    if (result == FVM_OK)
    {
        fvm_graphics_target_size(device, width, height);
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_target.h. */
FVM_API FVM_Result fvm_graphics_device_set_render_back(FVM_GraphicsDevice *device)
{
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result == FVM_OK)
    {
        fvm_graphics_target_drop(device);
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_target.h. */
FVM_API FVM_Result fvm_graphics_device_set_render_texture(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, int with_depth)
{
    return fvm_graphics_device_set_render_texture_multisample(device, texture, face,
        FVM_GRAPHICS_REFERENCE_SAMPLE_1, with_depth);
}


/* EN/RU: Contract/Договор — graphics_multisample.h. */
FVM_API FVM_Result fvm_graphics_device_set_render_texture_multisample(
    FVM_GraphicsDevice *device, FVM_GraphicsHandle texture, unsigned int face,
    unsigned int samples, int with_depth)
{
    return fvm_graphics_target_select(device, texture, face, samples, with_depth, 0);
}


/* EN/RU: Contract/Договор — graphics_target_private.h. */
FVM_Result fvm_graphics_target_select(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int samples,
    int with_depth, int preserve_depth)
{
    FvmTextureTarget next;
    FVM_GraphicsTextureEncoding encoding;
    FVM_GraphicsPipelineState previous;
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    size_t p;
    unsigned long retained;
    if (result != FVM_OK)
    {
        return result;
    }
    if (!fvm_graphics_multisample_valid(samples) || (with_depth != 0 && with_depth != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if ((samples > FVM_GRAPHICS_REFERENCE_SAMPLE_1 && !device->reference_multisample_cpu) ||
        !device->draw.read_back || !device->draw.replace_back ||
        !device->geometry.buffer_read || !device->pipeline.configure_state)
    {
        return FVM_UNSUPPORTED;
    }
    memset(&next, 0, sizeof(next));
    next.span.struct_size = sizeof(next.span);
    result = fvm_graphics_texture_level(device, texture, face, 0, &next.span);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_graphics_texture_encoding(device, texture, &encoding);
    if (result != FVM_OK)
    {
        return result;
    }
    next.half_color = encoding == FVM_GRAPHICS_TEXTURE_RGBA16F;
    if ((encoding != FVM_GRAPHICS_TEXTURE_RGBA && !next.half_color) ||
        fvm_graphics_device_lookup(device, texture)->streaming_level)
    {
        return FVM_UNSUPPORTED;
    }
    next.texture = texture;
    next.face = face;
    next.sample_count = samples;
    next.depth_bytes = with_depth ? (size_t)next.span.width * next.span.height * samples * FVM_DRAW_DEPTH_STRIDE : 0U;
    next.color_bytes = samples > FVM_GRAPHICS_REFERENCE_SAMPLE_1 ? next.span.bytes * samples : 0U;
    next.colors_dirty = next.color_bytes != 0U;
    retained = device->info.used_bytes - (unsigned long)device->target.depth_bytes -
        (unsigned long)device->target.color_bytes - (unsigned long)device->target.aux_bytes;
    if (next.color_bytes + next.depth_bytes > device->config.byte_limit - retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    previous.struct_size = sizeof(previous);
    result = fvm_graphics_device_get_pipeline(device, &previous);
    if (result != FVM_OK && result != FVM_NOT_FOUND)
    {
        return result;
    }
    if (result == FVM_OK)
    {
        next.pipeline = previous;
        next.pipeline.viewport.x = 0;
        next.pipeline.viewport.y = 0;
        next.pipeline.viewport.width = next.span.width;
        next.pipeline.viewport.height = next.span.height;
        next.pipeline.scissor_enabled = 0;
        next.pipeline.scissor = next.pipeline.viewport;
    }
    else
    {
        result = fvm_graphics_pipeline_init(&next.pipeline, next.span.width, next.span.height);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (next.color_bytes)
    {
        next.colors = (unsigned char *)malloc(next.color_bytes);
        if (!next.colors)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    if (preserve_depth && next.depth_bytes && device->target.depth &&
        device->target.span.width == next.span.width && device->target.span.height == next.span.height &&
        device->target.sample_count == samples)
    {
        /* EN: No fallible steps remain. Transfer ownership but leave the
         * byte count for drop to debit before charging the new scope.
         * RU: Все проверки завершены. Передать владение, оставив число
         * байт для списания до учёта новой области. */
        next.stencil = device->target.stencil;
        next.depth = device->target.depth;
        device->target.depth = NULL;
    }
    else if (next.depth_bytes)
    {
        next.depth = (unsigned char *)malloc(next.depth_bytes);
        if (!next.depth)
        {
            free(next.colors);
            return FVM_OUT_OF_MEMORY;
        }
        next.stencil = *fvm_graphics_target_stencil(device);
        for (p = 0; p < next.depth_bytes; p += FVM_DRAW_DEPTH_STRIDE)
        {
            fvm_draw_depth_write(next.depth + p, FVM_DRAW_DEPTH_MAX);
            next.depth[p + FVM_DRAW_STENCIL_OFFSET] = 0;
        }
    }
    else
    {
        next.pipeline.depth_test = 0;
        next.pipeline.depth_write = 0;
        fvm_draw_stencil_reset(&next.stencil);
    }
    fvm_graphics_target_drop(device);
    device->target = next;
    device->info.used_bytes += (unsigned long)next.depth_bytes + (unsigned long)next.color_bytes;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_target_private.h. */
FVM_Result fvm_graphics_target_clear(FVM_GraphicsDevice *device, FVM_RasterColor color)
{
    const size_t bytes = device->target.span.bytes;
    unsigned char *pixels;
    size_t i;
    FVM_Result result;
    if (device->target.aux_mask)
    {
        return clear_mrt(device, color);
    }
    pixels = (unsigned char *)malloc(bytes);
    if (!pixels)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (device->target.half_color)
    {
        double rgba[4];
        rgba[0] = color.r / 255.0;
        rgba[1] = color.g / 255.0;
        rgba[2] = color.b / 255.0;
        rgba[3] = color.a / 255.0;
        memset(pixels, 0, FVM_GRAPHICS_RGBA16F_BYTES);
        result = fvm_graphics_half_write(pixels, rgba, FVM_GRAPHICS_WRITE_ALL);
        if (result == FVM_OK)
        {
            for (i = FVM_GRAPHICS_RGBA16F_BYTES; i < bytes; i += FVM_GRAPHICS_RGBA16F_BYTES)
            {
                memcpy(pixels + i, pixels, FVM_GRAPHICS_RGBA16F_BYTES);
            }
            result = fvm_graphics_texture_upload_half(device, device->target.texture,
                device->target.face, 0, pixels, bytes);
        }
        free(pixels);
        return result;
    }
    for (i = 0; i < bytes; i += FVM_REFERENCE_RGBA_BYTES)
    {
        pixels[i] = color.r;
        pixels[i + 1U] = color.g;
        pixels[i + 2U] = color.b;
        pixels[i + 3U] = color.a;
    }
    result = fvm_graphics_texture_upload(device, device->target.texture,
        device->target.face, 0, pixels, bytes);
    free(pixels);
    return result;
}

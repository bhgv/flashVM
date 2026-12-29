/* Copyright (c) 2026 bhgv
 * EN: Common reference attachment and transactional surface configuration.
 * RU: Общая эталонная поверхность и транзакционная настройка.
 */
#include "graphics_device_internal.h"
#include "graphics_surface_pending.h"
#include "flashvm/graphics_multisample.h"
#include "graphics_depth_private.h"
#include "graphics_multisample_private.h"
#include "graphics_stencil_private.h"
#include "graphics_target_private.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: Contract/Договор — graphics_depth_private.h. */
unsigned long fvm_draw_depth_value(double depth)
{
    return depth <= 0.0 ? 0UL : depth >= 1.0 ? FVM_DRAW_DEPTH_MAX :
        (unsigned long)(depth * (double)FVM_DRAW_DEPTH_MAX + 0.5);
}


/* EN/RU: Contract/Договор — graphics_depth_private.h. */
unsigned long fvm_draw_depth_read(const unsigned char *pixel)
{
    return (unsigned long)pixel[0] | ((unsigned long)pixel[1] << 8U) |
        ((unsigned long)pixel[2] << 16U);
}


/* EN/RU: Contract/Договор — graphics_depth_private.h. */
void fvm_draw_depth_write(unsigned char *pixel, unsigned long value)
{
    pixel[0] = (unsigned char)value;
    pixel[1] = (unsigned char)(value >> 8U);
    pixel[2] = (unsigned char)(value >> 16U);
}


/* EN/RU: Contract/Договор — graphics_depth_private.h. */
int fvm_draw_depth_compare(FVM_GraphicsCompare compare, unsigned long incoming, unsigned long stored)
{
    switch (compare)
    {
        case FVM_GRAPHICS_COMPARE_NEVER: return 0;
        case FVM_GRAPHICS_COMPARE_LESS: return incoming < stored;
        case FVM_GRAPHICS_COMPARE_EQUAL: return incoming == stored;
        case FVM_GRAPHICS_COMPARE_LESS_EQUAL: return incoming <= stored;
        case FVM_GRAPHICS_COMPARE_GREATER: return incoming > stored;
        case FVM_GRAPHICS_COMPARE_NOT_EQUAL: return incoming != stored;
        case FVM_GRAPHICS_COMPARE_GREATER_EQUAL: return incoming >= stored;
        case FVM_GRAPHICS_COMPARE_ALWAYS: return 1;
    }
    return 0;
}


/* EN: Allocate all fallible common state before entering configure callback.
 * Only successful provider configure commits new dimensions, attachment,
 * and budget; old color samples and D24S8 survive any earlier error.
 * RU: Выделить всё общее состояние до callback configure. Только успех
 * провайдера публикует размеры, поверхность и бюджет; старое сохраняется. */
static FVM_Result prepare(FVM_GraphicsDevice *device, unsigned int width,
    unsigned int height, unsigned int samples, int with_depth, FVM_PendingSurface *pending)
{
    unsigned long color;
    unsigned long depth;
    unsigned long sample_color;
    unsigned long retained;
    unsigned char *attachment = NULL;
    unsigned char *sample_pixels = NULL;
    if (!device || !width || !height || width > FVM_GRAPHICS_DEVICE_MAX_DIM ||
        height > FVM_GRAPHICS_DEVICE_MAX_DIM ||
        !fvm_graphics_multisample_valid(samples) || (with_depth != 0 && with_depth != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if ((samples > FVM_GRAPHICS_REFERENCE_SAMPLE_1 && !device->reference_multisample_cpu) ||
        (with_depth && (!device->draw.read_back || !device->draw.replace_back)))
    {
        return FVM_UNSUPPORTED;
    }
    color = (unsigned long)width * height * 8UL;
    depth = with_depth ? color / 2UL * samples : 0UL;
    sample_color = samples > FVM_GRAPHICS_REFERENCE_SAMPLE_1 ? color / 2UL * samples : 0UL;
    retained = device->info.used_bytes - device->surface_bytes - device->depth_bytes -
        device->sample_color_bytes - (unsigned long)device->target.depth_bytes -
        (unsigned long)device->target.color_bytes - (unsigned long)device->target.aux_bytes;
    if (color + depth + sample_color > device->config.byte_limit - retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (sample_color)
    {
        sample_pixels = (unsigned char *)calloc((size_t)sample_color, 1U);
        if (!sample_pixels)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    if (depth)
    {
        size_t i;
        attachment = (unsigned char *)malloc((size_t)depth);
        if (!attachment)
        {
            free(sample_pixels);
            return FVM_OUT_OF_MEMORY;
        }
        for (i = 0; i < (size_t)depth; i += FVM_DRAW_DEPTH_STRIDE)
        {
            fvm_draw_depth_write(attachment + i, FVM_DRAW_DEPTH_MAX);
            attachment[i + FVM_DRAW_STENCIL_OFFSET] = 0;
        }
    }
    pending->device = device;
    pending->state = NULL;
    pending->depth = attachment;
    pending->colors = sample_pixels;
    pending->depth_bytes = depth;
    pending->sample_bytes = sample_color;
    pending->surface_bytes = color;
    pending->used_bytes = retained + color + depth + sample_color;
    pending->width = width;
    pending->height = height;
    pending->samples = samples;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_surface_pending.h. */
void fvm_graphics_surface_cancel(FVM_PendingSurface *pending)
{
    if (pending->state)
    {
        pending->device->backend.drop(pending->state);
        pending->device->backend.dispose(pending->state);
    }
    free(pending->depth);
    free(pending->colors);
}


/* EN/RU: Contract/Договор — graphics_surface_pending.h. */
void fvm_graphics_surface_commit(FVM_PendingSurface *pending)
{
    FVM_GraphicsDevice *device = pending->device;
    if (pending->state)
    {
        device->backend.drop(device->state);
        device->backend.dispose(device->state);
        device->state = pending->state;
    }
    fvm_graphics_target_drop(device);
    free(device->reference_depth);
    device->reference_depth = pending->depth;
    device->depth_bytes = pending->depth_bytes;
    free(device->reference_colors);
    device->reference_colors = pending->colors;
    device->sample_color_bytes = pending->sample_bytes;
    device->reference_sample_count = pending->samples;
    device->pipeline_valid = 0;
    fvm_draw_stencil_reset(&device->stencil_state);
    device->info.width = pending->width;
    device->info.height = pending->height;
    device->surface_bytes = pending->surface_bytes;
    device->info.used_bytes = pending->used_bytes;
}


/* EN/RU: Contract/Договор — graphics_surface_pending.h. */
FVM_Result fvm_graphics_surface_prepare(FVM_GraphicsDevice *device, unsigned int width,
    unsigned int height, unsigned int samples, int depth, FVM_PendingSurface *pending)
{
    FVM_Result result = prepare(device, width, height, samples, depth, pending);
    if (result == FVM_OK)
    {
        result = fvm_graphics_cpu_replacement(pending);
        if (result != FVM_OK)
        {
            fvm_graphics_surface_cancel(pending);
        }
    }
    return result;
}


/* EN: Ordinary configure retains the provider and its transactional callback.
 * RU: При обычной настройке сохраняем провайдера и его транзакционный вызов. */
static FVM_Result configure(FVM_GraphicsDevice *device, unsigned int width,
    unsigned int height, unsigned int samples, int with_depth)
{
    FVM_PendingSurface pending;
    FVM_Result result = prepare(device, width, height, samples, with_depth, &pending);
    if (result != FVM_OK)
    {
        return result;
    }
    result = device->backend.configure(device->state, width, height);
    if (result == FVM_OK)
    {
        fvm_graphics_surface_commit(&pending);
    }
    else
    {
        fvm_graphics_surface_cancel(&pending);
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_configure(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height)
{
    return configure(device, width, height, FVM_GRAPHICS_REFERENCE_SAMPLE_1, 0);
}


/* EN/RU: Contract/Договор — graphics_depth.h. */
FVM_API FVM_Result fvm_graphics_device_configure_reference_depth(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height)
{
    return configure(device, width, height, FVM_GRAPHICS_REFERENCE_SAMPLE_1, 1);
}


/* EN/RU: Contract/Договор — graphics_depth.h. */
FVM_API int fvm_graphics_device_has_reference_depth(const FVM_GraphicsDevice *device)
{
    size_t bytes;
    return device && !device->info.lost && fvm_graphics_target_depth(device, &bytes) != NULL;
}


/* EN/RU: Contract/Договор — graphics_depth.h. */
FVM_API FVM_Result fvm_graphics_device_clear_reference(FVM_GraphicsDevice *device,
    unsigned int mask, FVM_RasterColor color, double depth, unsigned int stencil)
{
    unsigned char *attachment;
    size_t bytes;
    const unsigned int aux = mask & (FVM_GRAPHICS_REFERENCE_CLEAR_DEPTH | FVM_GRAPHICS_REFERENCE_CLEAR_STENCIL);
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    if ((mask & ~FVM_GRAPHICS_REFERENCE_CLEAR_ALL) ||
        ((mask & FVM_GRAPHICS_REFERENCE_CLEAR_DEPTH) && !(depth >= 0.0 && depth <= 1.0)) ||
        ((mask & FVM_GRAPHICS_REFERENCE_CLEAR_STENCIL) && stencil > 255U))
    {
        return FVM_INVALID_ARGUMENT;
    }
    attachment = fvm_graphics_target_depth(device, &bytes);
    if (aux && !attachment)
    {
        return FVM_UNSUPPORTED;
    }
    if (mask & FVM_GRAPHICS_REFERENCE_CLEAR_COLOR)
    {
        result = fvm_graphics_device_clear(device, color);
    }
    if (result == FVM_OK && aux)
    {
        size_t i;
        const unsigned long value = mask & FVM_GRAPHICS_REFERENCE_CLEAR_DEPTH ? fvm_draw_depth_value(depth) : 0UL;
        for (i = 0; i < bytes; i += FVM_DRAW_DEPTH_STRIDE)
        {
            if (mask & FVM_GRAPHICS_REFERENCE_CLEAR_DEPTH)
            {
                fvm_draw_depth_write(attachment + i, value);
            }
            if (mask & FVM_GRAPHICS_REFERENCE_CLEAR_STENCIL)
            {
                attachment[i + FVM_DRAW_STENCIL_OFFSET] = (unsigned char)stencil;
            }
        }
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_depth.h. */
FVM_API FVM_Result fvm_graphics_device_read_reference_depth(const FVM_GraphicsDevice *device,
    void *out, size_t capacity)
{
    size_t bytes;
    const unsigned char *attachment;
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    attachment = fvm_graphics_target_depth(device, &bytes);
    if (!attachment)
    {
        return FVM_UNSUPPORTED;
    }
    if (!out || capacity < bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memcpy(out, attachment, bytes);
    return FVM_OK;
}



/* EN/RU: Contract/Договор — graphics_multisample.h. */
FVM_API FVM_Result fvm_graphics_device_configure_reference_multisample(
    FVM_GraphicsDevice *device, unsigned int width, unsigned int height,
    unsigned int samples, int with_depth)
{
    return configure(device, width, height, samples, with_depth);
}

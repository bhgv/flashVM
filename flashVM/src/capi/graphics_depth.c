/* Copyright (c) 2026 bhgv
 * EN: Common reference attachment and transactional surface configuration.
 * RU: Общая эталонная поверхность и транзакционная настройка.
 */
#include "graphics_device_internal.h"
#include "graphics_depth_private.h"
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
 * and budget; color and D24S8 old payloads survive any earlier error.
 * RU: Выделить всё общее состояние до callback configure. Только успех
 * провайдера публикует размеры, поверхность и бюджет; старое сохраняется. */
static FVM_Result configure(FVM_GraphicsDevice *device, unsigned int width,
    unsigned int height, int with_depth)
{
    unsigned long color;
    unsigned long depth;
    unsigned long retained;
    unsigned char *attachment = NULL;
    FVM_Result result;
    if (!device || !width || !height || width > FVM_GRAPHICS_DEVICE_MAX_DIM ||
        height > FVM_GRAPHICS_DEVICE_MAX_DIM)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (with_depth && (!device->draw.read_back || !device->draw.replace_back))
    {
        return FVM_UNSUPPORTED;
    }
    color = (unsigned long)width * height * 8UL;
    depth = with_depth ? color / 2UL : 0UL;
    retained = device->info.used_bytes - device->surface_bytes - device->depth_bytes -
        (unsigned long)device->target.depth_bytes;
    if (color + depth > device->config.byte_limit - retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (depth)
    {
        size_t i;
        attachment = (unsigned char *)malloc((size_t)depth);
        if (!attachment)
        {
            return FVM_OUT_OF_MEMORY;
        }
        for (i = 0; i < (size_t)depth; i += FVM_DRAW_DEPTH_STRIDE)
        {
            fvm_draw_depth_write(attachment + i, FVM_DRAW_DEPTH_MAX);
            attachment[i + FVM_DRAW_STENCIL_OFFSET] = 0;
        }
    }
    result = device->backend.configure(device->state, width, height);
    if (result == FVM_OK)
    {
        fvm_graphics_target_drop(device);
        free(device->reference_depth);
        device->reference_depth = attachment;
        device->depth_bytes = depth;
        device->pipeline_valid = 0;
        fvm_draw_stencil_reset(&device->stencil_state);
        device->info.width = width;
        device->info.height = height;
        device->surface_bytes = color;
        device->info.used_bytes = retained + color + depth;
    }
    else
    {
        free(attachment);
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_configure(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height)
{
    return configure(device, width, height, 0);
}


/* EN/RU: Contract/Договор — graphics_depth.h. */
FVM_API FVM_Result fvm_graphics_device_configure_reference_depth(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height)
{
    return configure(device, width, height, 1);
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

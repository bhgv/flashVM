/* Copyright (c) 2026 bhgv
 * EN: Shared field edits and clipped scissor, no guest/provider duplication.
 * RU: Общие изменения полей и отсечение scissor без дублирования.
 */
#include "graphics_device_internal.h"
#include "graphics_target_private.h"
#include "flashvm/graphics_depth.h"
#include <float.h>
#include <math.h>
#include <string.h>


/* EN: Borrow the canonical state or full configured surface defaults.
 * RU: Получить каноническое состояние или defaults настроенной поверхности. */
static FVM_Result current(FVM_GraphicsDevice *device, FVM_GraphicsPipelineState *state)
{
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    state->struct_size = sizeof(*state);
    result = fvm_graphics_device_get_pipeline(device, state);
    return result == FVM_NOT_FOUND ?
        fvm_graphics_pipeline_init(state, device->info.width, device->info.height) : result;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_set_culling(FVM_GraphicsDevice *device, FVM_GraphicsCull cull)
{
    FVM_GraphicsPipelineState state;
    FVM_Result result = current(device, &state);
    if (result != FVM_OK)
    {
        return result;
    }
    state.cull = cull;
    return fvm_graphics_device_set_pipeline(device, &state);
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_set_color_mask(FVM_GraphicsDevice *device, unsigned int mask)
{
    FVM_GraphicsPipelineState state;
    FVM_Result result = current(device, &state);
    if (result != FVM_OK)
    {
        return result;
    }
    state.color_mask = mask;
    return fvm_graphics_device_set_pipeline(device, &state);
}


/* EN: Test finite binary64 before arithmetic or integer conversion.
 * RU: Проверить конечность binary64 до вычислений и приведения к целому. */
static int finite_number(double value)
{
    return value >= -DBL_MAX && value <= DBL_MAX;
}


/* EN: Clip one finite interval; overflow of a positive end is saturated.
 * Coordinates are clipped before rounding/conversion to unsigned pixels.
 * RU: Отсечь конечный интервал; переполнение положительного конца насыщается.
 * Координаты ограничены до округления и приведения к пикселям. */
static int interval(double start, double span, unsigned int limit,
    unsigned int *origin, unsigned int *length)
{
    double end;
    unsigned int last;
    if (span <= 0.0 || start >= (double)limit)
    {
        return 0;
    }
    end = start > 0.0 && span > DBL_MAX - start ? DBL_MAX : start + span;
    if (end <= 0.0 || !(end > start))
    {
        return 0;
    }
    *origin = start <= 0.0 ? 0U : (unsigned int)floor(start);
    last = end >= (double)limit ? limit : (unsigned int)ceil(end);
    *length = last - *origin;
    return *length != 0U;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_set_scissor_rect(FVM_GraphicsDevice *device,
    int enabled, double x, double y, double width, double height)
{
    FVM_GraphicsPipelineState state;
    FVM_Result result = current(device, &state);
    if (result != FVM_OK)
    {
        return result;
    }
    if ((enabled != 0 && enabled != 1) ||
        (enabled && (!finite_number(x) || !finite_number(y) ||
            !finite_number(width) || !finite_number(height))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    state.scissor_enabled = enabled;
    if (enabled)
    {
        unsigned int target_width;
        unsigned int target_height;
        fvm_graphics_target_size(device, &target_width, &target_height);
        if (!interval(x, width, target_width, &state.scissor.x, &state.scissor.width) ||
            !interval(y, height, target_height, &state.scissor.y, &state.scissor.height))
        {
            memset(&state.scissor, 0, sizeof(state.scissor));
        }
    }
    return fvm_graphics_device_set_pipeline(device, &state);
}


/* EN/RU: Contract/Договор — graphics_depth.h. */
FVM_API FVM_Result fvm_graphics_device_set_depth_state(FVM_GraphicsDevice *device,
    int test, int write, FVM_GraphicsCompare compare)
{
    FVM_GraphicsPipelineState state;
    FVM_Result result = current(device, &state);
    if (result != FVM_OK)
    {
        return result;
    }
    state.depth_test = test;
    state.depth_write = write;
    state.compare = compare;
    return fvm_graphics_device_set_pipeline(device, &state);
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_set_blend_factors(FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactor source, FVM_GraphicsBlendFactor destination)
{
    FVM_GraphicsPipelineState state;
    FVM_Result result;
    if ((unsigned int)source >= FVM_GRAPHICS_FACTOR_COUNT ||
        (unsigned int)destination >= FVM_GRAPHICS_FACTOR_COUNT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = current(device, &state);
    if (result != FVM_OK)
    {
        return result;
    }
    state.blend = (FVM_GraphicsBlend)(FVM_GRAPHICS_BLEND_FACTORS_BASE +
        (unsigned int)source * FVM_GRAPHICS_FACTOR_COUNT + (unsigned int)destination);
    return fvm_graphics_device_set_pipeline(device, &state);
}

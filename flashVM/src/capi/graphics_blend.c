/* Copyright (c) 2026 bhgv
 * EN: Common reference blend factors and normalized additive equation.
 * RU: Общие факторы эталонного смешивания и нормированное аддитивное уравнение.
 */
#include "graphics_device_internal.h"


void fvm_graphics_blend_reset(FVM_GraphicsBlendFactorsState *state)
{
    state->struct_size = sizeof(*state);
    state->enabled = 0;
    state->source = FVM_GRAPHICS_FACTOR_ONE;
    state->destination = FVM_GRAPHICS_FACTOR_ZERO;
}


static FVM_Result ready(const FVM_GraphicsDevice *device)
{
    const FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    return device->draw.read_back && device->draw.replace_back ? FVM_OK : FVM_UNSUPPORTED;
}


FVM_API FVM_Result fvm_graphics_device_set_blend_factors(FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactor source, FVM_GraphicsBlendFactor destination)
{
    const FVM_Result result = ready(device);
    if (result != FVM_OK)
    {
        return result;
    }
    if ((unsigned int)source > FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_ALPHA ||
        (unsigned int)destination > FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_ALPHA)
    {
        return FVM_INVALID_ARGUMENT;
    }
    device->blend_factors.enabled = 1;
    device->blend_factors.source = source;
    device->blend_factors.destination = destination;
    return FVM_OK;
}


FVM_API FVM_Result fvm_graphics_device_get_blend_factors(const FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactorsState *out)
{
    FVM_Result result;
    if (!out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = ready(device);
    if (result == FVM_OK)
    {
        *out = device->blend_factors;
    }
    return result;
}


/* EN: Select a factor in one lane of the original normalized inputs.
 * RU: Выбрать фактор компоненты исходных нормированных величин. */
static double factor(FVM_GraphicsBlendFactor kind, const double *source,
    const double *destination, unsigned int lane)
{
    switch (kind)
    {
        case FVM_GRAPHICS_FACTOR_ZERO: return 0.0;
        case FVM_GRAPHICS_FACTOR_ONE: return 1.0;
        case FVM_GRAPHICS_FACTOR_SOURCE_COLOR: return source[lane];
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_SOURCE_COLOR: return 1.0 - source[lane];
        case FVM_GRAPHICS_FACTOR_SOURCE_ALPHA: return source[3];
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_SOURCE_ALPHA: return 1.0 - source[3];
        case FVM_GRAPHICS_FACTOR_DESTINATION_COLOR: return destination[lane];
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_COLOR: return 1.0 - destination[lane];
        case FVM_GRAPHICS_FACTOR_DESTINATION_ALPHA: return destination[3];
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_ALPHA: return 1.0 - destination[3];
    }
    return 0.0;
}


void fvm_graphics_blend_apply(const FVM_GraphicsBlendFactorsState *state,
    double *color, const unsigned char *destination)
{
    double source[4];
    double dst[4];
    unsigned int lane;
    for (lane = 0; lane < 4U; ++lane)
    {
        source[lane] = color[lane];
        dst[lane] = destination[lane] / 255.0;
    }
    for (lane = 0; lane < 4U; ++lane)
    {
        color[lane] = source[lane] * factor(state->source, source, dst, lane) +
            dst[lane] * factor(state->destination, source, dst, lane);
    }
}

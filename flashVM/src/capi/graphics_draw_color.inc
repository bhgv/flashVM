/* Copyright (c) 2026 bhgv
 * EN: Format-specific reference color stores. Included by graphics_draw_raster.c.
 * RU: Запись цвета по формату. Подключается graphics_draw_raster.c.
 */
#include "graphics_half_private.h"
#include "flashvm/graphics_render_mrt_ex.h"


/* EN: Calculate a single channel multiplier from the original RGBA pair.
 * RU: Вычислить множитель канала по исходной паре RGBA. */
static double blend_factor(unsigned int factor, const double *src, const double *dst,
    unsigned int lane)
{
    switch (factor)
    {
        case FVM_GRAPHICS_FACTOR_ONE: return 1.0;
        case FVM_GRAPHICS_FACTOR_SOURCE_COLOR: return src[lane];
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_SOURCE_COLOR: return 1.0 - src[lane];
        case FVM_GRAPHICS_FACTOR_SOURCE_ALPHA: return src[3];
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_SOURCE_ALPHA: return 1.0 - src[3];
        case FVM_GRAPHICS_FACTOR_DESTINATION_COLOR: return dst[lane];
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_COLOR: return 1.0 - dst[lane];
        case FVM_GRAPHICS_FACTOR_DESTINATION_ALPHA: return dst[3];
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_ALPHA: return 1.0 - dst[3];
        default: return 0.0;
    }
}


/* EN: Blend four double components against the unchanged destination.
 * Return zero for transparent source-over, negative for invalid opacity.
 * Factor pairs operate on raw float channels or normalized byte channels.
 * RU: Смешать четыре double с неизменённой целью. Ноль для прозрачного
 * source-over, отрицательный результат для ошибки альфы. Пары множителей
 * используют исходные float либо нормированные байтовые каналы. */
static int blend_channels(FVM_GraphicsBlend blend, const double *src, const double *dst,
    double *out)
{
    unsigned int lane;
    if (blend == FVM_GRAPHICS_BLEND_SOURCE_OVER)
    {
        const double sa = src[3];
        const double da = dst[3];
        double remain;
        if (!(sa >= 0.0 && sa <= 1.0 && da >= 0.0 && da <= 1.0))
        {
            return -1;
        }
        if (sa == 0.0)
        {
            return 0;
        }
        remain = da * (1.0 - sa);
        out[3] = sa + remain;
        for (lane = 0; lane < 3; ++lane)
        {
            out[lane] = (src[lane] * sa + dst[lane] * remain) / out[3];
        }
    }
    else
    {
        const unsigned int pair = (unsigned int)blend - FVM_GRAPHICS_BLEND_FACTORS_BASE;
        for (lane = 0; lane < 4; ++lane)
        {
            out[lane] = src[lane] * blend_factor(pair / FVM_GRAPHICS_FACTOR_COUNT, src, dst, lane) +
                dst[lane] * blend_factor(pair % FVM_GRAPHICS_FACTOR_COUNT, src, dst, lane);
        }
    }
    return 1;
}


/* EN: Write source to sample index of slot in borrowed scratch storage.
 * Color mask applies after blending. Reject invalid half results before
 * publishing any attachment. Byte rendering keeps normalized saturation.
 * RU: Записать source в пробу index цели slot в рабочей памяти. Маска
 * применяется после смешивания. Ошибка half до публикации всех целей.
 * Байтовые каналы по-прежнему нормированы с насыщением. */
static FVM_Result write_target_color(const FvmDrawTarget *target, const float *source,
    unsigned char *pixels, size_t index, unsigned int slot)
{
    const int half = (target->half_color_mask & (1U << slot)) != 0;
    const FVM_GraphicsMrtColor *color = target->mrt && (target->mrt->overrides & (1U << slot)) ?
        target->mrt->color + slot : NULL;
    const unsigned int mask = color ? color->color_mask : target->state.color_mask;
    const FVM_GraphicsBlend blend = color ? color->blend : target->state.blend;
    unsigned char *pixel = pixels + index * (half ? FVM_GRAPHICS_RGBA16F_BYTES : FVM_REFERENCE_RGBA_BYTES);
    double src[4], dst[4], out[4];
    const double *result = src;
    unsigned int lane;
    if (!mask)
    {
        return FVM_OK;
    }
    for (lane = 0; lane < 4; ++lane)
    {
        src[lane] = half ? source[lane] : unit(source[lane]);
    }
    if (blend != FVM_GRAPHICS_BLEND_REPLACE)
    {
        int changed;
        if (half)
        {
            if (fvm_graphics_half_texel(pixel, dst) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        else
        {
            for (lane = 0; lane < 4; ++lane)
            {
                dst[lane] = pixel[lane] / 255.0;
            }
        }
        changed = blend_channels(blend, src, dst, out);
        if (changed <= 0)
        {
            return changed ? FVM_INVALID_ARGUMENT : FVM_OK;
        }
        result = out;
    }
    if (half)
    {
        return fvm_graphics_half_write(pixel, result, mask);
    }
    for (lane = 0; lane < 4; ++lane)
    {
        if (mask & (1U << lane))
        {
            pixel[lane] = rgba8(result[lane]);
        }
    }
    return FVM_OK;
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Apply AVM2 color transforms in the native bitmap buffer and share
 * Flash-compatible ARGB rounding with the byte transfer methods.
 * RU: Применять преобразования AVM2 в нативном буфере и использовать общее
 * округление ARGB Flash в методах побайтовой передачи.
 */
#include "bitmap.hpp"
#include "bitmap_color.hpp"
#include "activation.hpp"
#include "bitmap_color_constants.h"
#include "../standard/bitmap_state.hpp"
#include "../standard/color_transform_state.hpp"
#include "../standard/transform_constants.h"
#include "flashvm/stage.h"

namespace fvm_avm2
{
namespace
{
#include "bitmap_alpha_factors.inc"


/* EN: Convert a coefficient to the saturated signed 16-bit format, mapping NaN to zero.
 * RU: Привести коэффициент к знаковому 16-битному формату с насыщением и NaN как нулём. */
int coefficient(double value)
{
    if (value != value)
    {
        return 0;
    }
    if (value <= FVM_AVM2_BITMAP_COLOR_MIN)
    {
        return FVM_AVM2_BITMAP_COLOR_MIN;
    }
    return value >= FVM_AVM2_BITMAP_COLOR_MAX ? FVM_AVM2_BITMAP_COLOR_MAX : static_cast<int>(value);
}


/* EN: Round an edge to the nearest even integer on ties, then bound it to extent.
 * RU: Округлить границу до ближайшего целого, при равенстве до чётного, и ограничить extent. */
unsigned int bitmap_edge(double value, unsigned int extent)
{
    if (!(value > 0))
    {
        return 0;
    }
    if (value >= extent)
    {
        return extent;
    }
    const unsigned int lower = static_cast<unsigned int>(value);
    const double fraction = value - lower;
    return lower + (fraction > 0.5 || (fraction == 0.5 && (lower & 1U)));
}


/* EN: Apply multiplier and offset to one byte. Shift negative products by
 * flooring the quotient so that the result has the same sign behavior on every port.
 * RU: Применить множитель и смещение к байту. Для отрицательного произведения
 * округлить частное вниз, чтобы поведение совпадало на всех архитектурах. */
unsigned char transformed(unsigned char channel, int multiplier, int offset)
{
    const int product = channel * multiplier;
    const int unit = FVM_AVM2_BITMAP_COLOR_ONE;
    const int scaled = product >= 0 ? product / unit : -((-product + unit - 1) / unit);
    const int sum = scaled + offset;
    const int max_channel = FVM_AVM2_BITMAP_CHANNEL_MAX;
    return static_cast<unsigned char>(sum < 0 ? 0 : sum > max_channel ? max_channel : sum);
}
}


/* EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
void bitmap_flash_rgb(unsigned char *pixel)
{
    const unsigned int alpha = pixel[FVM_AVM2_BITMAP_ALPHA_INDEX];
    if (alpha == FVM_AVM2_BITMAP_CHANNEL_MAX)
    {
        return;
    }
    const unsigned int max_channel = FVM_AVM2_BITMAP_CHANNEL_MAX;
    const unsigned int fraction_bits = FVM_AVM2_BITMAP_ALPHA_FACTOR_BITS;
    const uint32_t half = 1U << (fraction_bits - 1U);
    for (unsigned int i = 0; i < FVM_AVM2_BITMAP_ALPHA_INDEX; ++i)
    {
        const uint32_t premultiplied = (static_cast<uint32_t>(pixel[i]) * alpha + max_channel / 2U) / max_channel;
        pixel[i] = static_cast<unsigned char>((premultiplied * FlashAlphaFactor[alpha] + half) >> fraction_bits);
    }
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result transform_bitmap_colors(Script &script, FVM_Object &bitmap, FVM_Object &rectangle,
                                   FVM_Object &transform, FVM_Value &out)
{
    fvm_value_undefined(&out);
    const char *const fields[] = {"x", "y", "width", "height"};
    double geometry[4];
    const FVM_Result read = fvm_geometry_detail::numbers(script.context, &rectangle, fields, 4, geometry);
    if (read != FVM_OK)
    {
        return read;
    }
    return transform_color_region(script.work, bitmap, geometry, transform);
}


/* [GC:] EN/RU: Contract in bitmap_color.hpp. / Договор в bitmap_color.hpp. */
FVM_Result transform_color_region(FVM_ExecutionWorkScope &work, FVM_Object &bitmap,
                                  const double *geometry, FVM_Object &transform)
{
    FVM_BitmapState *pixels = fvm_bitmap_pixels(&bitmap);
    if (!pixels || pixels->disposed)
    {
        return FVM_OK;
    }
    const unsigned int left = bitmap_edge(geometry[0], pixels->width);
    const unsigned int top = bitmap_edge(geometry[1], pixels->height);
    const unsigned int right = bitmap_edge(geometry[0] + geometry[2], pixels->width);
    const unsigned int bottom = bitmap_edge(geometry[1] + geometry[3], pixels->height);
    if (left >= right || top >= bottom)
    {
        return FVM_OK;
    }
    double parameters[FVM_TRANSFORM_COLOR_COMPONENT_COUNT];
    if (!fvm_color_transform_values(bitmap.owner, &transform, parameters))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned int channels = FVM_AVM2_BITMAP_CHANNELS;
    const unsigned int alpha = FVM_AVM2_BITMAP_ALPHA_INDEX;
    const int unit = FVM_AVM2_BITMAP_COLOR_ONE;
    int multiplier[channels];
    int offset[channels];
    bool changes = false;
    for (unsigned int i = 0; i < channels; ++i)
    {
        multiplier[i] = coefficient(parameters[i] * unit);
        offset[i] = coefficient(parameters[i + channels]);
        const bool changed_multiplier = i == alpha ? multiplier[i] < unit : multiplier[i] != unit;
        changes = changes || changed_multiplier || offset[i] != 0;
    }
    if (!changes)
    {
        return FVM_OK;
    }
    const size_t area = static_cast<size_t>(right - left) * (bottom - top);
    for (size_t i = 0; i < area; i += FVM_AVM2_BITMAP_COLOR_WORK_PIXELS)
    {
        const FVM_Result budget = work.step();
        if (budget != FVM_OK)
        {
            return budget;
        }
    }
    for (unsigned int y = top; y < bottom; ++y)
    {
        unsigned char *pixel = pixels->pixels.begin() + (static_cast<size_t>(y) * pixels->width + left) * channels;
        for (unsigned int x = left; x < right; ++x, pixel += channels)
        {
            if (!pixel[alpha])
            {
                continue;
            }
            bitmap_flash_rgb(pixel);
            for (unsigned int i = 0; i < channels; ++i)
            {
                pixel[i] = transformed(pixel[i], multiplier[i], offset[i]);
            }
            if (!pixels->transparent)
            {
                pixel[alpha] = FVM_AVM2_BITMAP_CHANNEL_MAX;
            }
            bitmap_flash_rgb(pixel);
        }
    }
    return fvm_bitmap_publish_write(bitmap);
}
}

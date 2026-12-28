/* Copyright (c) 2026 bhgv
 * EN: Bounded scalar reference texture sampling over provider byte reads.
 * RU: Ограниченная скалярная выборка текстуры через чтение байтов провайдера.
 */
#include "graphics_device_internal.h"
#include "flashvm/graphics_sampler.h"
#include <float.h>
#include <math.h>
#include <string.h>


/* EN: Normalize one finite coordinate before any integer conversion.
 * RU: Нормировать конечную координату до целочисленного преобразования. */
static double normalized(double value, FVM_GraphicsTextureWrap wrap)
{
    if (wrap == FVM_GRAPHICS_TEXTURE_REPEAT)
    {
        double fraction = value - floor(value);
        /* EN: A tiny negative input can round its fraction up to one.
         * RU: Дробная часть малого отрицательного входа может округлиться к 1. */
        return fraction == 1.0 ? 1.0 - DBL_EPSILON : fraction;
    }
    if (value < 0.0)
    {
        return 0.0;
    }
    return value > 1.0 ? 1.0 : value;
}


/* EN: Resolve a tap index in [-1,size] after normalized conversion.
 * RU: Разрешить индекс [-1,size] после нормированного преобразования. */
static unsigned int tap_index(int index, unsigned int size, FVM_GraphicsTextureWrap wrap)
{
    if (index < 0)
    {
        return wrap == FVM_GRAPHICS_TEXTURE_REPEAT ? size - 1U : 0U;
    }
    if ((unsigned int)index >= size)
    {
        return wrap == FVM_GRAPHICS_TEXTURE_REPEAT ? 0U : size - 1U;
    }
    return (unsigned int)index;
}


/* EN: Read exactly one already-resolved RGBA8 tap. The validated span is
 * borrowed and its dimensions/offset guarantee a checked provider range.
 * RU: Прочитать ровно один разрешённый RGBA8-тексель. Проверенные размеры
 * и смещение заимствованного span гарантируют допустимый диапазон. */
static FVM_Result read_tap(FVM_GraphicsDevice *device, const DeviceBuffer *entry,
    const FVM_GraphicsTextureLevel *span, unsigned int x, unsigned int y,
    unsigned char rgba[4])
{
    const size_t offset = span->offset + ((size_t)y * span->width + x) * 4U;
    return device->geometry.buffer_read(device->state, entry->native, offset, rgba, 4U);
}


/* EN: Return one coordinate's first tap, second tap and interpolation weight.
 * The normalized coordinate times the maximum side fits an int.
 * RU: Вернуть первый/второй тексели оси и вес интерполяции.
 * Нормированная координата, умноженная на максимальную сторону, входит в int. */
static void linear_axis(double coord, unsigned int size, FVM_GraphicsTextureWrap wrap,
    unsigned int *first, unsigned int *second, double *weight)
{
    double pos = coord * size - 0.5;
    int base = (int)floor(pos);
    *first = tap_index(base, size, wrap);
    *second = tap_index(base + 1, size, wrap);
    *weight = pos - base;
}


/* EN/RU: Public contract / Договор — graphics_sampler.h. */
FVM_API FVM_Result fvm_graphics_texture_sample(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    double u, double v, FVM_GraphicsTextureWrap wrap_u, FVM_GraphicsTextureWrap wrap_v,
    FVM_GraphicsTextureFilter filter, double out_rgba[4])
{
    const DeviceBuffer *entry;
    FVM_GraphicsTextureLevel span;
    unsigned char taps[4][4];
    double rgba[4];
    unsigned int x[2];
    unsigned int y[2];
    double fx;
    double fy;
    unsigned int i;
    FVM_Result result;
    if (!device || !out_rgba || !(u >= -DBL_MAX && u <= DBL_MAX) ||
        !(v >= -DBL_MAX && v <= DBL_MAX) ||
        (wrap_u != FVM_GRAPHICS_TEXTURE_CLAMP && wrap_u != FVM_GRAPHICS_TEXTURE_REPEAT) ||
        (wrap_v != FVM_GRAPHICS_TEXTURE_CLAMP && wrap_v != FVM_GRAPHICS_TEXTURE_REPEAT) ||
        (filter != FVM_GRAPHICS_TEXTURE_NEAREST && filter != FVM_GRAPHICS_TEXTURE_LINEAR))
    {
        return FVM_INVALID_ARGUMENT;
    }
    span.struct_size = sizeof(span);
    result = fvm_graphics_texture_level(device, texture, face, level, &span);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!device->geometry.buffer_read)
    {
        return FVM_UNSUPPORTED;
    }
    entry = fvm_graphics_device_lookup(device, texture);
    u = normalized(u, wrap_u);
    v = normalized(v, wrap_v);
    if (filter == FVM_GRAPHICS_TEXTURE_NEAREST)
    {
        x[0] = tap_index((int)floor(u * span.width), span.width, wrap_u);
        y[0] = tap_index((int)floor(v * span.height), span.height, wrap_v);
        result = read_tap(device, entry, &span, x[0], y[0], taps[0]);
        if (result != FVM_OK)
        {
            return result;
        }
        for (i = 0; i < 4U; ++i)
        {
            rgba[i] = taps[0][i] / 255.0;
        }
    }
    else
    {
        linear_axis(u, span.width, wrap_u, x, x + 1, &fx);
        linear_axis(v, span.height, wrap_v, y, y + 1, &fy);
        for (i = 0; i < 4U; ++i)
        {
            result = read_tap(device, entry, &span, x[i % 2U], y[i / 2U], taps[i]);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        for (i = 0; i < 4U; ++i)
        {
            double top = taps[0][i] * (1.0 - fx) + taps[1][i] * fx;
            double bottom = taps[2][i] * (1.0 - fx) + taps[3][i] * fx;
            rgba[i] = (top * (1.0 - fy) + bottom * fy) / 255.0;
        }
    }
    memcpy(out_rgba, rgba, sizeof(rgba));
    return FVM_OK;
}

/* Copyright (c) 2026 bhgv
 * EN: Apply Flash blur, shadow, glow and bevel filters to a detached layer.
 * RU: Применение размытия, тени, свечения и фаски Flash к отдельному слою.
 */
#include "display_filter_pixels.hpp"
#include "../standard/blur.hpp"
#include <cmath>
#include <cstring>

namespace
{


/* EN: Copy straight pixels into a cropped premultiplied or alpha-only scratch plane.
 * RU: Перенести пиксели в обрезанный буфер с предумножением или только с альфой. */
void source_plane(const FVM_RasterSurface &surface, const FVM_FilterRect &region, unsigned channels,
    fvm_detail::vector<double> &source)
{
    double *out = source.begin();
    for (unsigned y = region.top; y < region.bottom; ++y)
    {
        const unsigned char *pixel = surface.pixels + y * surface.stride + region.left * 4;
        for (unsigned x = region.left; x < region.right; ++x, pixel += 4)
        {
            if (channels == 4)
            {
                for (unsigned channel = 0; channel < 3; ++channel)
                {
                    *out++ = pixel[channel] * pixel[3] / 255.0;
                }
            }
            *out++ = pixel[3];
        }
    }
}


/* EN: Restore straight RGBA after all channels were blurred in premultiplied form.
 * RU: Вернуть прямые RGBA после размытия предварительно умноженных компонент. */
void restore_blur(FVM_RasterSurface &surface, const FVM_FilterRect &area, const fvm_detail::vector<double> &pixels)
{
    const double *input = pixels.begin();
    for (unsigned y = area.top; y < area.bottom; ++y)
    {
        unsigned char *pixel = surface.pixels + y * surface.stride + area.left * 4;
        for (unsigned x = area.left; x < area.right; ++x, pixel += 4, input += 4)
        {
            pixel[3] = fvm_filter_byte(input[3]);
            for (unsigned channel = 0; channel < 3; ++channel)
            {
                pixel[channel] = pixel[3] ? fvm_filter_byte(input[channel] * 255 / input[3]) : 0;
            }
        }
    }
}


/* EN: Borrow alpha at one integer tap, using transparent extension outside the crop.
 * RU: Взять одну целочисленную альфу с прозрачным продолжением за границей. */
double alpha_at(const fvm_detail::vector<double> &plane, unsigned width, unsigned height, int x, int y)
{
    return x >= 0 && y >= 0 && (unsigned)x < width && (unsigned)y < height ? plane[(size_t)y * width + x] : 0;
}


/* EN: Bilinearly sample shifted alpha at the requested layer pixel.
 * RU: Билинейно прочитать альфу со смещением в пикселях слоя. */
double displaced(const fvm_detail::vector<double> &plane, const FVM_FilterRect &region, double x, double y)
{
    const double px = x - region.left;
    const double py = y - region.top;
    const int ix = (int)std::floor(px);
    const int iy = (int)std::floor(py);
    const double fx = px - ix;
    const double fy = py - iy;
    const unsigned width = region.right - region.left;
    const unsigned height = region.bottom - region.top;
    double upper = alpha_at(plane, width, height, ix, iy) * (1 - fx) + alpha_at(plane, width, height, ix + 1, iy) * fx;
    double lower = alpha_at(plane, width, height, ix, iy + 1) * (1 - fx) +
        alpha_at(plane, width, height, ix + 1, iy + 1) * fx;
    return (upper * (1 - fy) + lower * fy) / 255.0;
}


/* EN: Interpolate a straight RGBA ramp, using the last stop at an exact duplicate ratio.
 * RU: Интерполировать градиент RGBA с последней точкой среди совпадающих позиций. */
FVM_RasterColor ramp(const fvm_detail::vector<FVM_FilterStop> &stops, double ratio)
{
    size_t index = 0;
    while (index + 1 < stops.size() && stops[index + 1].ratio <= ratio)
    {
        ++index;
    }
    const FVM_FilterStop &a = stops[index];
    if (index + 1 == stops.size() || ratio <= a.ratio)
    {
        return a.color;
    }
    const FVM_FilterStop &b = stops[index + 1];
    const double amount = (ratio - a.ratio) / (b.ratio - a.ratio);
    const FVM_RasterColor color = {fvm_filter_byte(a.color.r + (b.color.r - a.color.r) * amount),
        fvm_filter_byte(a.color.g + (b.color.g - a.color.g) * amount),
        fvm_filter_byte(a.color.b + (b.color.b - a.color.b) * amount),
        fvm_filter_byte(a.color.a + (b.color.a - a.color.a) * amount)};
    return color;
}


/* EN: Combine the source pixel and tint in the requested order using straight alpha.
 * RU: Объединить пиксель и цвет эффекта в заданном порядке с прямой альфой. */
void tint_pixel(unsigned char *pixel, const FVM_RasterColor &color, double amount, bool overlay, bool keep)
{
    const unsigned char tint[] = {color.r, color.g, color.b};
    const double alpha = amount * color.a;
    const double old = keep ? pixel[3] : 0;
    const double input = overlay ? alpha : alpha * (1 - old / 255.0);
    const double base = overlay ? old * (1 - alpha / 255.0) : old;
    const double total = base + input;
    pixel[3] = fvm_filter_byte(total);
    for (unsigned channel = 0; channel < 3; ++channel)
    {
        pixel[channel] = pixel[3] ? fvm_filter_byte((pixel[channel] * base + tint[channel] * input) / total) : 0;
    }
}
}


/* EN/RU: See display_filter_pixels.hpp. / См. display_filter_pixels.hpp. */
void fvm_display_shade_extent(const FVM_DisplayFilter &filter, unsigned &radius_x, unsigned &radius_y,
    double &dx, double &dy)
{
    radius_x = fvm_blur_radius(filter.blur_x) * filter.passes;
    radius_y = fvm_blur_radius(filter.blur_y) * filter.passes;
    dx = filter.kind == FVM_FILTER_BLUR ? 0 : std::cos(filter.angle) * filter.distance;
    dy = filter.kind == FVM_FILTER_BLUR ? 0 : std::sin(filter.angle) * filter.distance;
}


/* EN/RU: See display_filter_pixels.hpp. / См. display_filter_pixels.hpp. */
FVM_Result fvm_display_shade(FVM_RasterSurface &surface, const FVM_DisplayFilter &filter, size_t available)
{
    const bool blur = filter.kind == FVM_FILTER_BLUR;
    if (blur && (!filter.passes || (filter.blur_x <= 1 && filter.blur_y <= 1)))
    {
        return FVM_OK;
    }
    FVM_FilterRect bounds = fvm_filter_bounds(surface);
    if (bounds.left >= bounds.right || bounds.top >= bounds.bottom)
    {
        return FVM_OK;
    }
    unsigned radius_x, radius_y;
    double dx, dy;
    fvm_display_shade_extent(filter, radius_x, radius_y, dx, dy);
    FVM_FilterRect plane = fvm_filter_expand(bounds, surface, radius_x, radius_y);
    const unsigned width = plane.right - plane.left;
    const unsigned height = plane.bottom - plane.top;
    const unsigned channels = blur ? 4 : 1;
    if (height > available / (2 * sizeof(double)) / channels / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t count = (size_t)width * height * channels;
    fvm_detail::vector<double> source(count), scratch(count);
    source_plane(surface, plane, channels, source);
    for (unsigned pass = 0; pass < filter.passes; ++pass)
    {
        fvm_blur_pass(source, scratch, width, height, filter.blur_x, true, channels);
        fvm_blur_pass(scratch, source, width, height, filter.blur_y, false, channels);
    }
    if (blur)
    {
        restore_blur(surface, plane, source);
        return FVM_OK;
    }

    const bool bevel = filter.kind == FVM_FILTER_BEVEL || filter.kind == FVM_FILTER_GRADIENT_BEVEL;
    FVM_FilterRect output = fvm_filter_expand(plane, surface, (unsigned)std::ceil(std::fabs(dx)),
        (unsigned)std::ceil(std::fabs(dy)));
    const bool keep = filter.composite && !filter.knockout;
    for (unsigned y = output.top; y < output.bottom; ++y)
    {
        unsigned char *pixel = surface.pixels + y * surface.stride + output.left * 4;
        for (unsigned x = output.left; x < output.right; ++x, pixel += 4)
        {
            const double alpha = pixel[3] / 255.0;
            const double low = displaced(source, plane, x - dx, y - dy);
            double shade = low;
            FVM_RasterColor color = filter.colors[0];
            if (bevel)
            {
                shade = low - displaced(source, plane, x + dx, y + dy);
                if (shade < 0)
                {
                    color = filter.colors[1];
                }
            }
            const double strength = (bevel ? std::fabs(shade) : filter.inner ? 1 - shade : shade) * filter.strength;
            double amount = strength < 1 ? strength : 1;
            if (!filter.stops.empty())
            {
                const double ratio = bevel ? 127.5 + (shade < 0 ? -amount : amount) * 127.5 : amount * 255;
                color = ramp(filter.stops, ratio);
            }
            if (!filter.on_top)
            {
                if (filter.inner)
                {
                    amount *= alpha;
                }
                else if (filter.knockout || !keep)
                {
                    amount *= 1 - alpha;
                }
            }
            tint_pixel(pixel, color, amount, filter.inner || filter.on_top, keep);
        }
    }
    return FVM_OK;
}

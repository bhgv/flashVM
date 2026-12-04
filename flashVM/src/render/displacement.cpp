/* Copyright (c) 2026 bhgv
 * EN: Sample displacement in straight RGBA with premultiplied interpolation at fractional offsets.
 * RU: Выборка смещения в RGBA с предумножением альфы при дробных смещениях.
 */
#include "display_filter_pixels.hpp"
#include <cmath>
#include <cstring>

namespace
{
const double channel_midpoint = 128.0; /* Byte value that preserves the source location. */
const double channel_range = 256.0;    /* Divisor in Flash's displacement formula. */


/* EN: Borrow one pixel in a validated surface. / RU: Взять пиксель проверенного растра. */
const unsigned char *pixel(const FVM_RasterSurface &image, unsigned int x, unsigned int y)
{
    return image.pixels + static_cast<size_t>(y) * image.stride + static_cast<size_t>(x) * 4U;
}


/* EN: Read a specified channel or return the neutral value for any other selector.
 * RU: Прочитать канал или вернуть нейтральное значение для другого селектора. */
double component(const unsigned char *map, long selector)
{
    switch (selector)
    {
    case FVM_DISPLACEMENT_RED:
        return map[0];
    case FVM_DISPLACEMENT_GREEN:
        return map[1];
    case FVM_DISPLACEMENT_BLUE:
        return map[2];
    case FVM_DISPLACEMENT_ALPHA:
        return map[3];
    default:
        return channel_midpoint;
    }
}


/* EN: Normalize a continuous sample position before using integer indices.
 * RU: Нормализовать непрерывную координату до целочисленного приведения. */
double phase(double position, unsigned int low, unsigned int high, bool wrap)
{
    if (!wrap)
    {
        return position < low ? low : position > high - 1U ? high - 1U : position;
    }
    if (position >= low && position < high)
    {
        return position;
    }
    const double width = high - low;
    const double remainder = std::fmod(position - low, width);
    const double wrapped = low + (remainder < 0 ? remainder + width : remainder);
    return wrapped >= high ? static_cast<double>(low) : wrapped;
}


/* EN: Sample RGBA at a continuous position. Blend colors after premultiplying by alpha.
 * RU: Прочитать RGBA по дробной координате, смешивая компоненты с предумноженной альфой. */
void sample(const FVM_RasterSurface &source, const FVM_FilterRect &bounds, double x, double y, bool wrap,
    unsigned char *out)
{
    x = phase(x, bounds.left, bounds.right, wrap);
    y = phase(y, bounds.top, bounds.bottom, wrap);
    const unsigned int x0 = static_cast<unsigned int>(x), y0 = static_cast<unsigned int>(y);
    const double fx = x - x0, fy = y - y0;
    if (fx == 0 && fy == 0)
    {
        std::memcpy(out, pixel(source, x0, y0), 4);
        return;
    }
    const unsigned int x1 = x0 + 1U < bounds.right ? x0 + 1U : wrap ? bounds.left : x0;
    const unsigned int y1 = y0 + 1U < bounds.bottom ? y0 + 1U : wrap ? bounds.top : y0;
    const unsigned char *const taps[] = {pixel(source, x0, y0), pixel(source, x1, y0),
        pixel(source, x0, y1), pixel(source, x1, y1)};
    const double weights[] = {(1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy};
    double alpha = 0, channels[3] = {0, 0, 0};
    for (unsigned int tap = 0; tap < 4; ++tap)
    {
        const double contribution = weights[tap] * taps[tap][3];
        alpha += contribution;
        for (unsigned int channel = 0; channel < 3; ++channel)
        {
            channels[channel] += taps[tap][channel] * contribution;
        }
    }
    out[3] = fvm_filter_byte(alpha);
    for (unsigned int channel = 0; channel < 3; ++channel)
    {
        out[channel] = out[3] ? fvm_filter_byte(channels[channel] / alpha) : 0;
    }
}


/* EN: Clip a geometric edge before converting it to an image index.
 * RU: Ограничить геометрическую границу перед преобразованием в индекс растра. */
unsigned int clipped_edge(double coordinate, unsigned int extent)
{
    return coordinate <= 0 ? 0 : coordinate >= extent ? extent : static_cast<unsigned int>(coordinate);
}
}


/* EN/RU: See displacement.hpp. / См. displacement.hpp. */
void fvm_displace_pixels(const FVM_RasterSurface &source, const FVM_FilterRect &bounds,
    const FVM_RasterSurface &map, const FVM_Displacement &parameters, const FVM_RasterPoint &map_origin,
    const FVM_RasterPoint &view_scale, unsigned int start_x, unsigned int start_y, FVM_RasterSurface &output)
{
    const double scale_x = parameters.scale_x * view_scale.x / channel_range;
    const double scale_y = parameters.scale_y * view_scale.y / channel_range;
    const bool wrap = parameters.mode == FVM_DISPLACEMENT_WRAP;
    const unsigned char color[] = {parameters.color.r, parameters.color.g, parameters.color.b, parameters.color.a};
    for (unsigned int row = 0; row < output.height; ++row)
    {
        const unsigned int y = start_y + row;
        const double map_y = (y + 0.5 - map_origin.y) / view_scale.y;
        unsigned char *out = output.pixels + static_cast<size_t>(row) * output.stride;
        for (unsigned int col = 0; col < output.width; ++col, out += 4)
        {
            const unsigned int x = start_x + col;
            const double map_x = (x + 0.5 - map_origin.x) / view_scale.x;
            if (!(map_x >= 0 && map_y >= 0 && map_x < map.width && map_y < map.height))
            {
                std::memcpy(out, pixel(source, x, y), 4);
                continue;
            }
            const unsigned char *point = pixel(map, static_cast<unsigned int>(map_x), static_cast<unsigned int>(map_y));
            const double shifted_x = x + (component(point, parameters.component_x) - channel_midpoint) * scale_x;
            const double shifted_y = y + (component(point, parameters.component_y) - channel_midpoint) * scale_y;
            const bool outside = shifted_x + 0.5 < bounds.left || shifted_x + 0.5 >= bounds.right ||
                shifted_y + 0.5 < bounds.top || shifted_y + 0.5 >= bounds.bottom;
            if (outside && parameters.mode == FVM_DISPLACEMENT_COLOR)
            {
                std::memcpy(out, color, 4);
            }
            else if (outside && parameters.mode == FVM_DISPLACEMENT_IGNORE)
            {
                std::memcpy(out, pixel(source, x, y), 4);
            }
            else
            {
                sample(source, bounds, shifted_x, shifted_y, wrap, out);
            }
        }
    }
}


/* EN/RU: See display_filter_pixels.hpp. / См. display_filter_pixels.hpp. */
FVM_Result fvm_display_displace(FVM_RasterSurface &surface, const FVM_DisplayFilter &filter, size_t available,
    const FVM_PathBounds *geometry)
{
    if (filter.map_pixels.empty())
    {
        return FVM_OK;
    }
    FVM_FilterRect bounds = fvm_filter_bounds(surface);
    double origin_x = bounds.left, origin_y = bounds.top;
    if (geometry)
    {
        const double left = std::floor(geometry->x_min), top = std::floor(geometry->y_min);
        const double right = std::ceil(geometry->x_max), bottom = std::ceil(geometry->y_max);
        if (!(right - left <= FVM_DISPLACEMENT_MAX_SIDE && bottom - top <= FVM_DISPLACEMENT_MAX_SIDE))
        {
            return FVM_OK;
        }
        origin_x = left < origin_x ? left : origin_x;
        origin_y = top < origin_y ? top : origin_y;
        bounds.left = clipped_edge(origin_x, surface.width);
        bounds.top = clipped_edge(origin_y, surface.height);
        const unsigned int far_x = clipped_edge(right, surface.width), far_y = clipped_edge(bottom, surface.height);
        bounds.right = far_x > bounds.right ? far_x : bounds.right;
        bounds.bottom = far_y > bounds.bottom ? far_y : bounds.bottom;
    }
    if (bounds.left >= bounds.right || bounds.top >= bounds.bottom)
    {
        return FVM_OK;
    }
    const unsigned int width = bounds.right - bounds.left, height = bounds.bottom - bounds.top;
    if (width > FVM_DISPLACEMENT_MAX_SIDE || height > FVM_DISPLACEMENT_MAX_SIDE)
    {
        return FVM_OK;
    }
    if (height > available / 4U / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<unsigned char> work(static_cast<size_t>(width) * height * 4U);
    FVM_RasterSurface output = {work.begin(), width, height, static_cast<size_t>(width) * 4U};
    const FVM_RasterSurface map = {const_cast<unsigned char *>(filter.map_pixels.begin()),
        filter.map_width, filter.map_height, static_cast<size_t>(filter.map_width) * 4U};
    const FVM_RasterPoint origin = {origin_x + filter.displacement.map_x * filter.view_scale.x,
        origin_y + filter.displacement.map_y * filter.view_scale.y};
    fvm_displace_pixels(surface, bounds, map, filter.displacement, origin, filter.view_scale,
        bounds.left, bounds.top, output);
    for (unsigned int y = 0; y < height; ++y)
    {
        unsigned char *dest = surface.pixels + static_cast<size_t>(bounds.top + y) * surface.stride + bounds.left * 4U;
        std::memcpy(dest, output.pixels + static_cast<size_t>(y) * output.stride, output.stride);
    }
    return FVM_OK;
}

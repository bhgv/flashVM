/* Copyright (c) 2026 bhgv
 * EN: Apply color-matrix and convolution FILTERLIST effects to isolated pixels.
 * RU: Применение матрицы цвета и свёртки FILTERLIST к отдельному слою.
 */
#include "display_filter_pixels.hpp"
#include <cstring>

namespace
{


/* EN: Apply the four affine color rows to each source pixel, including alpha.
 * RU: Применить четыре строки матрицы к каждому пикселю вместе с альфой. */
void color_matrix(FVM_RasterSurface &surface, const FVM_FilterRect &bounds, const double *matrix)
{
    for (unsigned y = bounds.top; y < bounds.bottom; ++y)
    {
        unsigned char *output = surface.pixels + y * surface.stride + bounds.left * 4;
        for (unsigned x = bounds.left; x < bounds.right; ++x, output += 4)
        {
            const unsigned char color[] = {output[0], output[1], output[2], output[3]};
            for (unsigned channel = 0; channel < 4; ++channel)
            {
                const double *row = matrix + channel * 5;
                output[channel] = fvm_filter_byte(row[4] + row[0] * color[0] + row[1] * color[1] +
                    row[2] * color[2] + row[3] * color[3]);
            }
        }
    }
}


/* EN: Borrow one convolution tap, applying the declared sampling rule outside the box.
 * RU: Взять пиксель ядра с учётом правила выборки за границей прямоугольника. */
const unsigned char *tap(const unsigned char *data, unsigned width, unsigned height, int x, int y, bool clamp,
    const unsigned char *outside)
{
    if (x >= 0 && y >= 0 && (unsigned)x < width && (unsigned)y < height)
    {
        return data + ((size_t)y * width + x) * 4;
    }
    if (!clamp)
    {
        return outside;
    }
    unsigned column = x < 0 ? 0 : (unsigned)x >= width ? width - 1 : (unsigned)x;
    unsigned row = y < 0 ? 0 : (unsigned)y >= height ? height - 1 : (unsigned)y;
    return data + ((size_t)row * width + column) * 4;
}


/* EN: Snapshot the object's source before any output is written back.
 * RU: Скопировать область источника до записи первого результата. */
FVM_Result kernel(FVM_RasterSurface &surface, const FVM_FilterRect &bounds,
    const FVM_DisplayFilter &filter, size_t available)
{
    const unsigned width = bounds.right - bounds.left;
    const unsigned height = bounds.bottom - bounds.top;
    if (height > available / 4 / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t row_bytes = (size_t)width * 4;
    fvm_detail::vector<unsigned char> original(row_bytes * height);
    for (unsigned y = 0; y < height; ++y)
    {
        std::memcpy(original.begin() + y * row_bytes,
            surface.pixels + (bounds.top + y) * surface.stride + bounds.left * 4, row_bytes);
    }
    const unsigned char outside[] = {filter.colors[0].r, filter.colors[0].g, filter.colors[0].b, filter.colors[0].a};
    const int center_x = (int)filter.columns / 2;
    const int center_y = (int)filter.rows / 2;
    const double divisor = filter.divisor ? filter.divisor : 1;
    const unsigned channels = filter.preserve_alpha ? 3 : 4;
    for (unsigned y = 0; y < height; ++y)
    {
        unsigned char *output = surface.pixels + (bounds.top + y) * surface.stride + bounds.left * 4;
        for (unsigned x = 0; x < width; ++x, output += 4)
        {
            double total[4] = {0, 0, 0, 0};
            const double *coefficient = filter.matrix.begin();
            for (unsigned ky = 0; ky < filter.rows; ++ky)
            {
                for (unsigned kx = 0; kx < filter.columns; ++kx, ++coefficient)
                {
                    if (!*coefficient)
                    {
                        continue;
                    }
                    const unsigned char *source = tap(original.begin(), width, height,
                        (int)x + (int)kx - center_x, (int)y + (int)ky - center_y, filter.clamp, outside);
                    for (unsigned channel = 0; channel < channels; ++channel)
                    {
                        total[channel] += source[channel] * *coefficient;
                    }
                }
            }
            for (unsigned channel = 0; channel < channels; ++channel)
            {
                output[channel] = fvm_filter_byte(total[channel] / divisor + filter.bias);
            }
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See display_filter_pixels.hpp. / См. display_filter_pixels.hpp. */
FVM_Result fvm_display_adjust(FVM_RasterSurface &surface, const FVM_DisplayFilter &filter, size_t available)
{
    FVM_FilterRect bounds = fvm_filter_bounds(surface);
    if (bounds.left >= bounds.right || bounds.top >= bounds.bottom)
    {
        return FVM_OK;
    }
    if (filter.kind == FVM_FILTER_CONVOLUTION)
    {
        return kernel(surface, bounds, filter, available);
    }
    color_matrix(surface, bounds, filter.matrix.begin());
    return FVM_OK;
}

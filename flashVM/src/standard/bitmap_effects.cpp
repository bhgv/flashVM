/* Copyright (c) 2026 bhgv
 * EN: Apply AVM1 bitmap filters through bounded alias-safe native pixel snapshots.
 * RU: Применение фильтров AVM1 через ограниченные пиксельные снимки с поддержкой наложения.
 */
#include "filter_state.hpp"
#include "bitmap_region.hpp"
#include "blur.hpp"
#include "convolution.hpp"
#include "displacement_filter.hpp"
#include "shade_filter.hpp"
#include "../core/native_call_guard.hpp"
#include "../render/display_filter_pixels.hpp"
#include <cmath>
#include <cstring>

namespace
{
using namespace fvm_geometry_detail;

const size_t max_effect_scratch = 96UL * 1024UL * 1024UL; /* Bound the largest intermediate bitmap effect. */
const double bitmap_transparent_required = -6.0;          /* Flash failure for opaque shade-filter destinations. */


/* EN: Return the scratch limit for this context and bitmap filter.
 * RU: Вернуть ограничение памяти контекста для фильтра. */
size_t scratch_limit(FVM_Context *context)
{
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    return configured && configured < max_effect_scratch ? static_cast<size_t>(configured) : max_effect_scratch;
}


/* [GC:] EN: Sample live map and source pixels into an independent output before writing self.
 * RU: Считать карту и источник в отдельный буфер перед записью self. */
FVM_Result displacement(FVM_Context *context, FVM_Object *self, FVM_BitmapRegion &region,
    const FVM_Displacement &parameters, FVM_Object *map, FVM_Value *out)
{
    FVM_BitmapState *target = 0, *source = 0;
    if (fvm_bitmap_region_clip(self, region, target, source) != FVM_OK)
    {
        fvm_value_number(out, -1);
        return FVM_OK;
    }
    if (!region.width || !region.height)
    {
        return FVM_OK;
    }
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(map);
    const size_t bytes = static_cast<size_t>(region.width) * region.height * 4U;
    if (bytes > scratch_limit(context))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<unsigned char> work(bytes);
    const FVM_RasterSurface image = {source->pixels.begin(), source->width, source->height, source->width * 4U};
    FVM_RasterSurface mapping = {0, 0, 0, 0};
    if (bitmap && !bitmap->disposed && !bitmap->pixels.empty())
    {
        mapping.pixels = bitmap->pixels.begin();
        mapping.width = bitmap->width;
        mapping.height = bitmap->height;
        mapping.stride = bitmap->width * 4U;
    }
    FVM_RasterSurface output = {work.begin(), region.width, region.height, region.width * 4U};
    const FVM_FilterRect bounds = {0, 0, source->width, source->height};
    const FVM_RasterPoint origin = {static_cast<double>(parameters.map_x), static_cast<double>(parameters.map_y)};
    const FVM_RasterPoint identity = {1, 1};
    fvm_displace_pixels(image, bounds, mapping, parameters, origin, identity, region.sx, region.sy, output);
    for (unsigned int y = 0; y < region.height; ++y)
    {
        unsigned char *dest = target->pixels.begin() +
            (static_cast<size_t>(region.dy + y) * target->width + region.dx) * 4U;
        std::memcpy(dest, output.pixels + y * output.stride, output.stride);
        for (unsigned int x = 0; x < region.width; ++x)
        {
            unsigned char *pixel = dest + x * 4U;
            if (!target->transparent)
            {
                pixel[3] = 255;
            }
            else if (!pixel[3])
            {
                pixel[0] = pixel[1] = pixel[2] = 0;
            }
        }
    }
    return FVM_OK;
}


/* EN: Directional margins around the original source rectangle.
 * RU: Поля вокруг исходного прямоугольника. */
struct Padding
{
    long left;   /* Pixels added before the first column. */
    long top;    /* Pixels added before the first row. */
    long right;  /* Pixels added after the last column. */
    long bottom; /* Pixels added after the last row. */
};


/* EN: Derive conservative integer shade extents from blur support and signed light displacement.
 * RU: Вычислить целочисленные поля эффекта по радиусу размытия и направлению света. */
Padding shade_padding(const FVM_DisplayFilter &filter, bool sample)
{
    Padding padding = {0, 0, 0, 0};
    if (filter.inner && !sample)
    {
        return padding;
    }
    const long rx = fvm_blur_radius(filter.blur_x) * filter.passes;
    const long ry = fvm_blur_radius(filter.blur_y) * filter.passes;
    double x = std::cos(filter.angle) * filter.distance;
    double y = std::sin(filter.angle) * filter.distance;
    if (sample || filter.kind == FVM_FILTER_BEVEL || filter.kind == FVM_FILTER_GRADIENT_BEVEL)
    {
        x = std::fabs(x);
        y = std::fabs(y);
        padding.left = padding.right = rx + static_cast<long>(std::ceil(x));
        padding.top = padding.bottom = ry + static_cast<long>(std::ceil(y));
    }
    else
    {
        padding.left = static_cast<long>(std::ceil(rx - x > 0 ? rx - x : 0));
        padding.right = static_cast<long>(std::ceil(rx + x > 0 ? rx + x : 0));
        padding.top = static_cast<long>(std::ceil(ry - y > 0 ? ry - y : 0));
        padding.bottom = static_cast<long>(std::ceil(ry + y > 0 ? ry + y : 0));
    }
    return padding;
}


/* EN: Clamp one finite pixel bound before narrowing to an integer.
 * RU: Ограничить конечную координату до целочисленного приведения. */
long clip_boundary(double value, long low, long high)
{
    return value <= low ? low : value >= high ? high : static_cast<long>(value);
}


/* [GC:] EN: Render a shade effect into a padded scratch crop and copy only the affected destination rectangle.
 * RU: Отрисовать свет или тень с полями и скопировать только затронутую область назначения. */
FVM_Result shade(FVM_Context *context, FVM_Object *self, const FVM_BitmapRegion &region,
    const FVM_DisplayFilter &filter, FVM_Value *out)
{
    FVM_BitmapState *target = fvm_bitmap_pixels(self), *source = fvm_bitmap_pixels(region.source);
    if (!target || target->disposed || !source || source->disposed)
    {
        fvm_value_number(out, -1);
        return FVM_OK;
    }
    if (!target->transparent)
    {
        fvm_value_number(out, bitmap_transparent_required);
        return FVM_OK;
    }
    for (unsigned int i = 0; i < 4; ++i)
    {
        if (!(region.box[i] >= FVM_DISPLACEMENT_INT_MIN && region.box[i] <= FVM_DISPLACEMENT_INT_MAX))
        {
            return FVM_OK;
        }
    }
    const double sx = std::floor(region.box[0]), sy = std::floor(region.box[1]);
    const double dx = std::floor(region.destination[0]) - sx, dy = std::floor(region.destination[1]) - sy;
    if (!(dx >= 2.0 * FVM_DISPLACEMENT_INT_MIN && dx <= -2.0 * FVM_DISPLACEMENT_INT_MIN &&
          dy >= 2.0 * FVM_DISPLACEMENT_INT_MIN && dy <= -2.0 * FVM_DISPLACEMENT_INT_MIN))
    {
        return FVM_OK;
    }
    const long left = clip_boundary(sx, 0, source->width), top = clip_boundary(sy, 0, source->height);
    const long right = clip_boundary(sx + std::floor(region.box[2]), 0, source->width);
    const long bottom = clip_boundary(sy + std::floor(region.box[3]), 0, source->height);
    if (left >= right || top >= bottom)
    {
        return FVM_OK;
    }
    const Padding extent = shade_padding(filter, false);
    const long filtered_left = left - extent.left, filtered_top = top - extent.top;
    const long filtered_right = right + extent.right, filtered_bottom = bottom + extent.bottom;
    const long out_left = clip_boundary(-dx, filtered_left, filtered_right);
    const long out_top = clip_boundary(-dy, filtered_top, filtered_bottom);
    const long out_right = clip_boundary(target->width - dx, filtered_left, filtered_right);
    const long out_bottom = clip_boundary(target->height - dy, filtered_top, filtered_bottom);
    if (out_left >= out_right || out_top >= out_bottom)
    {
        return FVM_OK;
    }
    const Padding sample = shade_padding(filter, true);
    const long work_left = out_left - sample.left, work_top = out_top - sample.top;
    const long work_right = out_right + sample.right, work_bottom = out_bottom + sample.bottom;
    const unsigned int width = static_cast<unsigned int>(work_right - work_left);
    const unsigned int height = static_cast<unsigned int>(work_bottom - work_top);
    const size_t budget = scratch_limit(context);
    if (height > budget / 4U / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t bytes = static_cast<size_t>(width) * height * 4U;
    fvm_detail::vector<unsigned char> work(bytes);
    FVM_RasterSurface surface = {work.begin(), width, height, static_cast<size_t>(width) * 4U};
    const long read_left = clip_boundary(work_left, 0, source->width);
    const long read_right = clip_boundary(work_right, 0, source->width);
    const long read_top = clip_boundary(work_top, 0, source->height);
    const long read_bottom = clip_boundary(work_bottom, 0, source->height);
    if (read_left < read_right)
    {
        for (long y = read_top; y < read_bottom; ++y)
        {
            std::memcpy(surface.pixels + (y - work_top) * surface.stride + (read_left - work_left) * 4U,
                source->pixels.begin() + (static_cast<size_t>(y) * source->width + read_left) * 4U,
                static_cast<size_t>(read_right - read_left) * 4U);
        }
    }
    const FVM_Result result = fvm_display_shade(surface, filter, budget - bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    const unsigned int write_left = static_cast<unsigned int>(out_left + dx);
    const unsigned int write_top = static_cast<unsigned int>(out_top + dy);
    for (long row = 0; row < out_bottom - out_top; ++row)
    {
        std::memcpy(target->pixels.begin() + (static_cast<size_t>(write_top + row) * target->width + write_left) * 4U,
            surface.pixels + (out_top + row - work_top) * surface.stride + (out_left - work_left) * 4U,
            static_cast<size_t>(out_right - out_left) * 4U);
    }
    return FVM_OK;
}
}


/* [GC:] EN: Coerce geometry, then apply one native filter without aliasing the source.
 * RU: Преобразовать геометрию и применить нативный фильтр с учётом наложения на источник. */
FVM_Result
fvm_bitmap_apply_filter(FVM_Context *c, FVM_Object *self, unsigned n, const FVM_Value *args, FVM_Value *out, void *)
{


    /* [GC:] Retain source/filter/receiver across public region getters and native state validation.
     */
    FVM_NativeCallGuard guard(c);
    fvm_value_undefined(out);
    FVM_BitmapRegion region;
    FVM_Result r = fvm_bitmap_region_read(c, n, args, region);
    FVM_Object *filter = 0;
    if (r == FVM_OK)
    {
        r = object_argument(c, n, args, 3, filter);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    double blur[3];
    if (fvm_blur_values(c, filter, blur))
    {
        return fvm_blur_apply(c, self, region, blur, out);
    }
    FVM_Convolution convolution;
    if (fvm_convolution_values(c, filter, convolution))
    {
        return fvm_convolution_apply(c, self, region, convolution, out);
    }
    FVM_Displacement parameters;
    FVM_Object *map = 0;
    if (fvm_displacement_read(c, filter, parameters, map))
    {
        return displacement(c, self, region, parameters, map, out);
    }
    double matrix[20];
    if (!fvm_filter_matrix(c, filter, matrix))
    {
        FVM_DisplayFilter effect;
        bool known = false;
        r = fvm_shade_filter_read(c, filter, effect, known);
        if (r != FVM_OK)
        {
            return r;
        }
        return known ? shade(c, self, region, effect, out) : FVM_UNSUPPORTED;
    }
    FVM_BitmapState *target = 0, *source = 0;
    r = fvm_bitmap_region_clip(self, region, target, source);
    if (r != FVM_OK)
    {
        fvm_value_number(out, -1);
        return FVM_OK;
    }
    if (!region.width || !region.height)
    {
        return FVM_OK;
    }
    fvm_detail::vector<unsigned char> pixels;
    r = fvm_bitmap_region_snapshot(c, region, source, pixels);
    if (r != FVM_OK)
    {
        return r;
    }
    for (unsigned y = 0; y < region.height; ++y)
    {
        for (unsigned x = 0; x < region.width; ++x)
        {
            const unsigned char *input = pixels.begin() + ((size_t)y * region.width + x) * 4;
            unsigned char *dest =
                target->pixels.begin() + ((size_t)(region.dy + y) * target->width + region.dx + x) * 4;
            for (unsigned channel = 0; channel < 4; ++channel)
            {
                const double *row = matrix + channel * 5;
                double value = row[4];
                for (unsigned i = 0; i < 4; ++i)
                {
                    value += row[i] * input[i];
                }
                dest[channel] = value <= 0 ? 0 : value >= 255 ? 255 : (unsigned char)std::floor(value + 0.5);
            }
            if (!target->transparent)
            {
                dest[3] = 255;
            }
            if (!dest[3])
            {
                dest[0] = dest[1] = dest[2] = 0;
            }
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Return an independent Rectangle describing the selected filter's output.
 * RU: Вернуть независимый Rectangle с границами области вывода выбранного фильтра. */
FVM_Result
fvm_bitmap_filter_rect(FVM_Context *c, FVM_Object *self, unsigned n, const FVM_Value *args, FVM_Value *out, void *u)
{


    /* [GC:] Retain rectangle/filter and newly allocated typed output during property callbacks. */
    FVM_NativeCallGuard guard(c);
    fvm_value_number(out, -1);
    FVM_BitmapState *initial = fvm_bitmap_pixels(self);
    if (!initial || initial->disposed)
    {
        return FVM_OK;
    }
    fvm_value_undefined(out);
    FVM_Object *rect = 0, *filter = 0, *klass = 0;
    FVM_Result r = object_argument(c, n, args, 0, rect);
    if (r == FVM_OK)
    {
        r = object_argument(c, n, args, 1, filter);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    double coefficients[20];
    FVM_Convolution convolution;
    double blur[3];
    bool is_blur = fvm_blur_values(c, filter, blur);
    bool is_shade = false;
    FVM_DisplayFilter effect;
    FVM_Object *map = 0;
    if (!is_blur && !fvm_filter_matrix(c, filter, coefficients) && !fvm_convolution_values(c, filter, convolution) &&
        !fvm_displacement_read(c, filter, effect.displacement, map))
    {
        r = fvm_shade_filter_read(c, filter, effect, is_shade);
        if (r != FVM_OK || !is_shade)
        {
            return r == FVM_OK ? FVM_UNSUPPORTED : r;
        }
    }
    const char *const names[] = {"x", "y", "width", "height"};
    double box[4] = {0, 0, 0, 0};
    r = numbers(c, rect, names, 4, box);
    if (r == FVM_OK)
    {
        r = captured_class(c, u, "Rectangle", klass);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_BitmapState *current = fvm_bitmap_pixels(self);
    if (!current || current->disposed)
    {
        fvm_value_number(out, -1);
        return FVM_OK;
    }
    if (is_blur)
    {
        double x = fvm_blur_radius(blur[0]) * blur[2];
        double y = fvm_blur_radius(blur[1]) * blur[2];
        box[0] -= x;
        box[1] -= y;
        box[2] += 2 * x;
        box[3] += 2 * y;
    }
    else if (is_shade)
    {
        const Padding padding = shade_padding(effect, false);
        box[0] -= padding.left;
        box[1] -= padding.top;
        box[2] += padding.left + padding.right;
        box[3] += padding.top + padding.bottom;
    }
    FVM_Value values[4];
    for (unsigned i = 0; i < 4; ++i)
    {
        values[i] = scalar(box[i]);
    }
    return r == FVM_OK ? create(c, klass, FVM_GEOMETRY_RECTANGLE, names, 4, values, 0, out) : r;
}

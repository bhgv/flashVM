/* FlashVM: affine bitmap sampling, repeat/edge extension and alpha-aware bilinear filtering. */
#include "../render/quality_internal.hpp"
#include "../render/raster_blit.h"
#include "projective_paint_internal.hpp"

#include "flashvm/bitmap_paint.h"
#include "flashvm/affine.h"
#include "../details/vector.hpp"
#include <cmath>
#include <climits>
#include <cstring>
#include <new>

namespace
{


/* Validate a bounded host-owned RGBA surface before reading or allocating image storage. */
bool surface(const FVM_RasterSurface *value)
{
    return value && value->pixels && value->width && value->height && value->width <= 4096 && value->height <= 4096 &&
           value->stride >= (size_t)value->width * 4 && value->stride <= (size_t)INT_MAX / value->height;
}


/* Check a finite scalar without relying on C99 isfinite or host floating-point exception state. */
bool bounded(double value, double limit)
{
    return value >= -limit && value <= limit;
}


/* Validate immutable inputs and compute the inverse source-to-destination matrix. */
bool validate(const FVM_Path *path,
              FVM_RasterSurface *destination,
              const FVM_BitmapPaint *paint,
              int even_odd,
              FVM_Affine &inverse,
              FVM_PathBounds &bounds)
{
    if (!path || !surface(destination) || !paint || !surface(paint->source) ||
        (paint->repeat != 0 && paint->repeat != 1) || (paint->smoothing != 0 && paint->smoothing != 1) ||
        (even_odd != 0 && even_odd != 1))
    {
        return false;
    }
    bounds.x_min = bounds.y_min = 4096;
    bounds.x_max = bounds.y_max = -4096;
    for (size_t i = 0; i < fvm_path_count(path); ++i)
    {
        FVM_PathCommand command;
        if (fvm_path_get(path, i, &command) != FVM_OK)
        {
            return false;
        }
        unsigned count = command.verb == FVM_PATH_CLOSE       ? 0
                         : command.verb == FVM_PATH_CUBIC     ? 3
                         : command.verb == FVM_PATH_QUADRATIC ? 2
                                                              : 1;
        for (unsigned j = 0; j < count; ++j)
        {
            if (!bounded(command.x[j], 4096) || !bounded(command.y[j], 4096))
            {
                return false;
            }
            if (command.x[j] < bounds.x_min)
            {
                bounds.x_min = command.x[j];
            }
            if (command.x[j] > bounds.x_max)
            {
                bounds.x_max = command.x[j];
            }
            if (command.y[j] < bounds.y_min)
            {
                bounds.y_min = command.y[j];
            }
            if (command.y[j] > bounds.y_max)
            {
                bounds.y_max = command.y[j];
            }
        }
    }
    for (unsigned i = 0; i < 4; ++i)
    {
        if (!bounded(paint->multiply[i], 65536) || !bounded(paint->add[i], 65536))
        {
            return false;
        }
    }
    const FVM_Affine &m = paint->matrix;
    if (!bounded(m.xx, 1000000) || !bounded(m.yx, 1000000) || !bounded(m.xy, 1000000) || !bounded(m.yy, 1000000) ||
        !bounded(m.x0, 1000000) || !bounded(m.y0, 1000000))
    {
        return false;
    }
    double determinant = m.xx * m.yy - m.xy * m.yx;
    if (!(std::fabs(determinant) >= 1e-20))
    {
        return false;
    }
    inverse.xx = m.yy / determinant;
    inverse.xy = -m.xy / determinant;
    inverse.yx = -m.yx / determinant;
    inverse.yy = m.xx / determinant;
    inverse.x0 = -(inverse.xx * m.x0 + inverse.xy * m.y0);
    inverse.y0 = -(inverse.yx * m.x0 + inverse.yy * m.y0);
    return true;
}
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)


/* Select a finite integer pixel coordinate with wrapping or edge extension before narrowing. */
unsigned index(double value, unsigned count, bool repeat)
{
    if (repeat)
    {
        value = std::fmod(value, (double)count);
        if (value < 0)
        {
            value += count;
        }
    }
    else
    {
        if (value < 0)
        {
            return 0;
        }
        if (value >= count)
        {
            return count - 1;
        }
    }
    return (unsigned)value;
}


/* Clamp and round a final straight RGBA color component. */
unsigned char component(double value)
{
    return !(value > 0) ? 0 : value >= 255 ? 255 : (unsigned char)(value + 0.5);
}


/* EN: Blend an alpha-aware bitmap sample directly into a nonaliasing destination pixel.
 * RU: Наложить выборку с учётом альфы на пиксель отдельного растра. */
static void preview_over(unsigned char *dst, const unsigned char *src)
{
    const unsigned alpha = src[3];
    if (!alpha)
    {
        return;
    }
    if (dst[3] == 255)
    {
        for (unsigned channel = 0; channel < 3; ++channel)
        {
            dst[channel] = (unsigned char)((src[channel] * alpha + dst[channel] * (255 - alpha) + 127) / 255);
        }
        return;
    }
    const unsigned base = dst[3] * (255 - alpha);
    const unsigned total = alpha * 255 + base;
    for (unsigned channel = 0; channel < 3; ++channel)
    {
        dst[channel] = (unsigned char)((src[channel] * alpha * 255 + dst[channel] * base + total / 2) / total);
    }
    dst[3] = (unsigned char)((total + 127) / 255);
}


/* Sample pixel centers with alpha-aware filtering, then apply the composed color transform. */
void sample(const FVM_BitmapPaint &paint, double x, double y, unsigned char *out)
{
    const FVM_RasterSurface &source = *paint.source;
    double values[4] = {0, 0, 0, 0};
    if (!paint.smoothing)
    {
        const unsigned char *pixel = source.pixels +
                                     index(std::floor(y), source.height, paint.repeat != 0) * source.stride +
                                     index(std::floor(x), source.width, paint.repeat != 0) * 4;
        for (unsigned i = 0; i < 4; ++i)
        {
            values[i] = pixel[i];
        }
    }
    else
    {
        x -= 0.5;
        y -= 0.5;
        double left = std::floor(x), top = std::floor(y), fx = x - left, fy = y - top;
        for (unsigned row = 0; row < 2; ++row)
        {
            for (unsigned column = 0; column < 2; ++column)
            {
                const unsigned char *pixel = source.pixels +
                                             index(top + row, source.height, paint.repeat != 0) * source.stride +
                                             index(left + column, source.width, paint.repeat != 0) * 4;
                double weight = (column ? fx : 1 - fx) * (row ? fy : 1 - fy);
                values[3] += pixel[3] * weight;
                for (unsigned i = 0; i < 3; ++i)
                {
                    values[i] += (double)pixel[i] * pixel[3] * weight;
                }
            }
        }
        for (unsigned i = 0; i < 3; ++i)
        {
            values[i] = values[3] ? values[i] / values[3] : 0;
        }
    }
    for (unsigned i = 0; i < 4; ++i)
    {
        out[i] = component(values[i] * paint.multiply[i] + paint.add[i]);
    }
}
#endif
} // namespace


/* EN: Shared texture sampler; callers validate surface and paint first.
 * RU: Общий sampler; вызывающие предварительно проверяют поверхность и стиль. */
FVM_Result fvm_bitmap_sample_rgba(const FVM_BitmapPaint &paint, double x, double y, unsigned char *out)
{
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    sample(paint, x, y, out);
    return FVM_OK;
#else
    (void)paint;
    (void)x;
    (void)y;
    (void)out;
    return FVM_UNSUPPORTED;
#endif
}


/* Initialize the complete sampling description without retaining any source pointer. */
extern "C" FVM_Result fvm_bitmap_paint_init(FVM_BitmapPaint *paint)
{
    if (!paint)
    {
        return FVM_INVALID_ARGUMENT;
    }
    paint->source = 0;
    paint->repeat = 1;
    paint->smoothing = 0;
    paint->matrix.xx = paint->matrix.yy = 1;
    paint->matrix.xy = paint->matrix.yx = paint->matrix.x0 = paint->matrix.y0 = 0;
    for (unsigned i = 0; i < 4; ++i)
    {
        paint->multiply[i] = 1;
        paint->add[i] = 0;
    }
    return FVM_OK;
}


/* Sample into independent temporary storage before compositing through the backend's path mask. */
extern "C" FVM_Result
fvm_path_draw_bitmap(const FVM_Path *path, FVM_RasterSurface *destination, const FVM_BitmapPaint *paint, int even_odd)
{
    return fvm_path_draw_bitmap_quality(path, destination, paint, even_odd, true);
}


/* Apply context-selected edge coverage without changing public standalone defaults. */
FVM_Result fvm_path_draw_bitmap_quality(
    const FVM_Path *path, FVM_RasterSurface *destination, const FVM_BitmapPaint *paint, int even_odd, bool antialias)
{
    return fvm_path_bitmap_paint_quality(path, destination, paint, 0, even_odd, antialias);
}


/* EN: Rasterize coverage and sample the borrowed image before writing the destination.
 * RU: Вычислить покрытие и прочитать заимствованное изображение перед записью результата. */
static FVM_Result bitmap_paint(const FVM_Path *path,
                                         FVM_RasterSurface *destination,
                                         const FVM_BitmapPaint *paint,
                                         double width,
                                         int even_odd,
                                         bool antialias,
                                         FVM_StrokeCaps cap,
                                         unsigned join,
                                         double miter_limit,
    const FVM_ProjectivePaintMap *projection, int offset_x, int offset_y)
{
    FVM_Affine inverse;
    FVM_PathBounds bounds;
    if (!cap.valid() || join > FVM_STROKE_JOIN_MITER ||
        !(miter_limit >= FVM_STROKE_MITER_MIN_LIMIT && miter_limit <= FVM_STROKE_MITER_MAX_LIMIT) ||
        !(width >= 0 && width <= FVM_BITMAP_STROKE_MAX_WIDTH) ||
        !validate(path, destination, paint, even_odd, inverse, bounds) ||
        (projection && (width || !fvm_projective_paint_map_valid(*projection))))
    {
        return FVM_INVALID_ARGUMENT;
    }
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    (void)antialias;
    (void)offset_x;
    (void)offset_y;
    return FVM_UNSUPPORTED;
#else
    try
    {
        const FVM_Path *placed = path;
        unsigned left = 0, top = 0, right = destination->width, bottom = destination->height;
        /* EN: Clip fills to the control-point hull. Integer translation preserves sample centers.
         * RU: Ограничить заливку оболочкой контрольных точек. Целый сдвиг сохраняет центры пикселей. */
        if (!width && bounds.x_min <= bounds.x_max)
        {
            const double x0 = std::floor(bounds.x_min) - 1;
            const double y0 = std::floor(bounds.y_min) - 1;
            const double x1 = std::ceil(bounds.x_max) + 1;
            const double y1 = std::ceil(bounds.y_max) + 1;
            if (x1 <= 0 || y1 <= 0 || x0 >= right || y0 >= bottom)
            {
                return FVM_OK;
            }
            left = x0 > 0 ? (unsigned)x0 : 0;
            top = y0 > 0 ? (unsigned)y0 : 0;
            right = x1 < right ? (unsigned)x1 : right;
            bottom = y1 < bottom ? (unsigned)y1 : bottom;
        }
        size_t stride = (size_t)(right - left) * 4;
        fvm_detail::vector<unsigned char> pixels(stride * (bottom - top));
        FVM_Path *shifted = 0;
        if (left || top)
        {
            FVM_Result result = fvm_path_create(&shifted);
            if (result == FVM_OK)
            {
                const FVM_Affine offset = {1, 0, 0, 1, -(double)left, -(double)top};
                result = fvm_path_append(shifted, path, &offset);
            }
            if (result != FVM_OK)
            {
                fvm_path_destroy(shifted);
                return result;
            }
            placed = shifted;
        }
        FVM_RasterSurface coverage = {pixels.begin(), right - left, bottom - top, stride};
        const FVM_RasterColor opaque = {255, 255, 255, 255};
        FVM_Result result = fvm_path_draw_quality(placed, &coverage, opaque, width, even_odd, antialias, cap, join, miter_limit);
        fvm_path_destroy(shifted);
        if (result != FVM_OK)
        {
            return result;
        }
        /* EN: Keep sampling separate from destination writes to preserve aliased bitmap fills.
         * RU: Завершить выборку до записи, сохраняя заливку из перекрывающегося изображения. */
        for (unsigned y = top; y < bottom; ++y)
        {
            for (unsigned x = left; x < right; ++x)
            {
                unsigned char *pixel = pixels.begin() + (y - top) * stride + (x - left) * 4;
                const unsigned mask = pixel[3];
                if (!mask)
                {
                    continue;
                }
                double lx = x + 0.5, ly = y + 0.5;
                if (projection && !fvm_projective_paint_local(*projection,
                        lx + offset_x, ly + offset_y, lx, ly))
                {
                    pixel[3] = 0;
                    continue;
                }
                const double sx = inverse.xx * lx + inverse.xy * ly + inverse.x0;
                const double sy = inverse.yx * lx + inverse.yy * ly + inverse.y0;
                sample(*paint, sx, sy, pixel);
                pixel[3] = (unsigned char)((pixel[3] * mask + 127) / 255);
            }
        }
        for (unsigned y = top; y < bottom; ++y)
        {
            for (unsigned x = left; x < right; ++x)
            {
                const unsigned char *source = pixels.begin() + (y - top) * stride + (x - left) * 4;
                unsigned char *dest = destination->pixels + y * destination->stride + x * 4;
                const unsigned a = source[3];
                if (!a)
                {
                    continue;
                }
                const unsigned alpha = a * 255 + dest[3] * (255 - a);
                for (unsigned channel = 0; channel < 3; ++channel)
                {
                    dest[channel] = (unsigned char)((source[channel] * a * 255 +
                        dest[channel] * dest[3] * (255 - a) + alpha / 2) / alpha);
                }
                dest[3] = (unsigned char)((alpha + 127) / 255);
            }
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
#endif
}


FVM_Result fvm_path_bitmap_paint_quality(const FVM_Path *path,
                                         FVM_RasterSurface *destination,
                                         const FVM_BitmapPaint *paint,
                                         double width,
                                         int even_odd,
                                         bool antialias,
                                         FVM_StrokeCaps cap,
                                         unsigned join,
                                         double miter_limit)
{
    return bitmap_paint(path, destination, paint, width, even_odd, antialias,
        cap, join, miter_limit, 0, 0, 0);
}

/* EN/RU: See flashvm/projective_paint.h. / См. flashvm/projective_paint.h. */
extern "C" FVM_Result fvm_path_draw_projective_bitmap(const FVM_Path *path,
    FVM_RasterSurface *target, const FVM_BitmapPaint *paint,
    const FVM_ProjectivePaintMap *map, int offset_x, int offset_y,
    int even_odd, int antialias)
{
    if (!map || (antialias != 0 && antialias != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return bitmap_paint(path, target, paint, 0, even_odd, antialias != 0,
        FVM_STROKE_CAP_ROUND, FVM_STROKE_JOIN_ROUND, FVM_STROKE_MITER_DEFAULT_LIMIT,
        map, offset_x, offset_y);
}


#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
namespace
{


/* EN: Skip fully transparent neighborhoods and copy flat, opaque interiors directly.
 * RU: Пропустить прозрачное окружение и копировать однородные непрозрачные участки сразу. */
void preview_sample(const FVM_BitmapPaint &paint, double x, double y, unsigned char *dst)
{
    const FVM_RasterSurface &src = *paint.source;
    if (x >= 0.5 && y >= 0.5 && x < src.width - 0.5 && y < src.height - 0.5)
    {
        const unsigned char *upper = src.pixels + (unsigned)(y - 0.5) * src.stride + (unsigned)(x - 0.5) * 4U;
        const unsigned char *lower = upper + src.stride;
        if (!(upper[3] || upper[7] || lower[3] || lower[7]))
        {
            return;
        }
        if (upper[3] == 255 && std::memcmp(upper, upper + 4, 4) == 0 &&
            std::memcmp(upper, lower, 4) == 0 && std::memcmp(upper, lower + 4, 4) == 0)
        {
            std::memcpy(dst, upper, 4);
            return;
        }
    }
    unsigned char pixel[4];
    sample(paint, x, y, pixel);
    preview_over(dst, pixel);
}
}
#endif


/* EN/RU: See raster_blit.h. / См. raster_blit.h. */
FVM_Result fvm_raster_affine_over(FVM_RasterSurface &dst, const FVM_RasterSurface &src, const FVM_Affine &pose)
{
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    (void)dst;
    (void)src;
    (void)pose;
    return FVM_UNSUPPORTED;
#else
    const double limit = 1000000;
    FVM_Affine inverse;
    if (!surface(&dst) || !surface(&src) || !bounded(pose.xx, limit) || !bounded(pose.xy, limit) ||
        !bounded(pose.yx, limit) || !bounded(pose.yy, limit) || !bounded(pose.x0, limit) ||
        !bounded(pose.y0, limit) || fvm_affine_invert(&pose, &inverse) != FVM_OK)
    {
        return FVM_UNSUPPORTED;
    }
    const int tx = (int)std::floor(pose.x0 + 0.5);
    const int ty = (int)std::floor(pose.y0 + 0.5);
    if (std::fabs(pose.xx - 1) < 1e-10 && std::fabs(pose.yy - 1) < 1e-10 &&
        std::fabs(pose.xy) < 1e-10 && std::fabs(pose.yx) < 1e-10 &&
        std::fabs(pose.x0 - tx) < 1e-10 && std::fabs(pose.y0 - ty) < 1e-10)
    {
        fvm_raster_over(&dst, &src, tx, ty);
        return FVM_OK;
    }
    const double ux = pose.xx * src.width, uy = pose.yx * src.width;
    const double vx = pose.xy * src.height, vy = pose.yy * src.height;
    const double left = pose.x0 + (ux < 0 ? ux : 0) + (vx < 0 ? vx : 0);
    const double right = left + std::fabs(ux) + std::fabs(vx);
    const double top = pose.y0 + (uy < 0 ? uy : 0) + (vy < 0 ? vy : 0);
    const double bottom = top + std::fabs(uy) + std::fabs(vy);
    if (left >= dst.width || top >= dst.height || right <= 0 || bottom <= 0)
    {
        return FVM_OK;
    }
    const unsigned x0 = left > 0 ? (unsigned)std::floor(left) : 0;
    const unsigned y0 = top > 0 ? (unsigned)std::floor(top) : 0;
    const unsigned x1 = right < dst.width ? (unsigned)std::ceil(right) : dst.width;
    const unsigned y1 = bottom < dst.height ? (unsigned)std::ceil(bottom) : dst.height;
    FVM_BitmapPaint paint;
    fvm_bitmap_paint_init(&paint);
    paint.source = &src;
    paint.repeat = 0;
    paint.smoothing = 1;
    for (unsigned y = y0; y < y1; ++y)
    {
        double sx = inverse.xx * (x0 + 0.5) + inverse.xy * (y + 0.5) + inverse.x0;
        double sy = inverse.yx * (x0 + 0.5) + inverse.yy * (y + 0.5) + inverse.y0;
        unsigned char *dst_pixel = dst.pixels + y * dst.stride + x0 * 4;
        for (unsigned x = x0; x < x1; ++x, dst_pixel += 4, sx += inverse.xx, sy += inverse.yx)
        {
            if (sx >= 0 && sx < src.width && sy >= 0 && sy < src.height)
            {
                preview_sample(paint, sx, sy, dst_pixel);
            }
        }
    }
    return FVM_OK;
#endif
}

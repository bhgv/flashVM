/* Copyright (c) 2027 bhgv
 * EN: One-pixel CPU wire preview for the retained BitmapData mesh. Reuse
 * admission projections and write only the owner's private RGBA scratch.
 * RU: Однопиксельный каркас сохранённой модели BitmapData на CPU. Повторно
 * использовать проекции проверки и писать только во временный буфер владельца.
 */
#ifndef FVM_BITMAP_MODEL_WIRE_HPP
#define FVM_BITMAP_MODEL_WIRE_HPP
#include "../capi/preview_bounds.hpp"
#include "../standard/bitmap_state.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace preview_wire
{


/* EN: Intersect the interval [first,last] of a segment a..b with the
 * visible half-open extent [0,limit) in one axis. Reject exterior parallels.
 * RU: Пересечь интервал [first,last] отрезка a..b с видимым полуинтервалом
 * [0,limit) вдоль одной оси. Отбросить внешние параллельные линии. */
inline bool clip(double a, double b, unsigned int limit, double &first, double &last)
{
    if ((a < 0 && b < 0) || (a >= limit && b >= limit))
    {
        return false;
    }
    if (a < 0 || a >= limit)
    {
        first = std::max(first, ((a < 0 ? 0.0 : limit)-a)/(b-a));
    }
    if (b < 0 || b >= limit)
    {
        last = std::min(last, ((b < 0 ? 0.0 : limit)-a)/(b-a));
    }
    return first <= last;
}


/* EN: Map a clipped coordinate to the containing pixel, including a
 * boundary intersection in the final column or row.
 * RU: Преобразовать отсечённую координату в пиксель. Пересечение границы
 * относится к последнему столбцу или строке. */
inline int pixel(double value, unsigned int limit)
{
    return static_cast<int>(std::max(0.0, std::min(value, static_cast<double>(limit-1U))));
}


/* EN: Canonicalize a,b so shared edges have identical tie breaks. Clip
 * before Bresenham. The padded Manhattan admission bounds all visits,
 * including both endpoints. rgba has width*height straight RGBA pixels.
 * RU: Упорядочить a,b для одинаковой отрисовки общего ребра. Отсечь до
 * алгоритма Брезенхема. Оценка манхэттенской длины покрывает оба конца.
 * В rgba находится width*height пикселей с прямой альфой. */
inline void line(unsigned char *rgba, unsigned int width, unsigned int height, const double *a, const double *b)
{
    if (a[0] > b[0] || (a[0] == b[0] && a[1] > b[1]))
    {
        std::swap(a, b);
    }
    double first = 0;
    double last = 1;
    if (!clip(a[0], b[0], width, first, last) || !clip(a[1], b[1], height, first, last))
    {
        return;
    }
    const double vx = b[0]-a[0];
    const double vy = b[1]-a[1];
    int x = pixel(a[0]+first*vx, width);
    int y = pixel(a[1]+first*vy, height);
    const int end_x = pixel(a[0]+last*vx, width);
    const int end_y = pixel(a[1]+last*vy, height);
    const int dx = end_x-x;
    const int dy = y <= end_y ? y-end_y : end_y-y;
    const int step_y = y <= end_y ? 1 : -1;
    int error = dx+dy;
    for (;;)
    {
        unsigned char *p = rgba+(static_cast<size_t>(y)*width+x)*4U;
        p[0] = 0x7b;
        p[1] = 0xe6;
        p[2] = 0xed;
        p[3] = 255;
        if (x == end_x && y == end_y)
        {
            break;
        }
        const int twice = 2*error;
        if (twice >= dy)
        {
            error += dy;
            ++x;
        }
        if (twice <= dx)
        {
            error += dx;
            y += step_y;
        }
    }
}


/* [GC:] EN: Render an already admitted bitmap and camera to private rgba
 * on the owner thread. Indexed geometry has fresh projected points from
 * samples_indexed. Triangle soup uses three local points, no allocation.
 * RU: Вывести допущенную модель bitmap камерой camera в отдельный rgba
 * в потоке владельца. Для индексированной геометрии проекции готовы после
 * samples_indexed. Для отдельных треугольников хватает трёх точек на стеке. */
inline void draw(const FVM_BitmapState &bitmap, const FvmPreviewCamera &camera, unsigned char *rgba)
{
    std::memset(rgba, 0, bitmap.pixels.size());
    if (!bitmap.transparent)
    {
        for (size_t i = 3; i < bitmap.pixels.size(); i += 4)
        {
            rgba[i] = 255;
        }
    }
    for (size_t i = 0; i < bitmap.preview_vertices.size(); i += 3)
    {
        double local[3][3];
        const double *p[3];
        for (unsigned int j = 0; j < 3; ++j)
        {
            if (bitmap.preview_projection.empty())
            {
                fvm_preview::project(camera, bitmap.preview_vertices[i+j], local[j]);
                p[j] = local[j];
            }
            else
            {
                p[j] = bitmap.preview_projection[bitmap.preview_corner_points[i+j]].values;
            }
        }
        line(rgba, bitmap.width, bitmap.height, p[0], p[1]);
        line(rgba, bitmap.width, bitmap.height, p[1], p[2]);
        line(rgba, bitmap.width, bitmap.height, p[2], p[0]);
    }
}
}
}
#endif

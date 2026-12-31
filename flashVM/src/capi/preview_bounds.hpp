/* Copyright (c) 2026 bhgv
 * EN: Shared arithmetic admission and conservative readback bounds for the
 * fixed camera. Borrow checked model corners only for the duration of a call.
 * RU: Общая арифметика допуска и консервативная область чтения фиксированной
 * камеры. Проверенные углы модели заимствуются только на время вызова.
 */
#ifndef FVM_PREVIEW_BOUNDS_HPP
#define FVM_PREVIEW_BOUNDS_HPP
#include "preview_mesh.hpp"
#include "flashvm/graphics_draw.h"
#include <algorithm>
#include <cmath>

namespace fvm_preview
{

/* EN: Apply one camera row to borrowed XYZ.
 * RU: Применить строку камеры к заимствованным XYZ. */
inline double dot(const float *row, const float *point)
{
    return static_cast<double>(row[0])*point[0] + static_cast<double>(row[1])*point[1] +
        static_cast<double>(row[2])*point[2];
}


/* EN: Project one checked corner, with reciprocal-distance depth.
 * RU: Спроецировать угол с глубиной в обратном расстоянии. */
inline void project(const FvmPreviewCamera &camera, const FvmPreviewVertex &vertex, double *out)
{
    const double w = 4.0 - dot(camera.rows[2], vertex.position);
    const double scale = 4.0 * camera.size / w;
    out[0] = camera.x + dot(camera.rows[0], vertex.position) * scale;
    out[1] = camera.y - dot(camera.rows[1], vertex.position) * scale;
    out[2] = std::max(0.0, std::min(1.0, 1.0 - 1.0/w));
}


/* EN: Conservative one-pixel GL_LINES visit bound from a padded clipped
 * segment box. Manhattan span bounds a line even after viewport clipping.
 * RU: Верхняя оценка проб GL_LINES шириной один пиксель по расширенному
 * отсечённому прямоугольнику ребра. Сумма длин по осям ограничивает линию. */
inline unsigned long line_samples(const double *a, const double *b, unsigned int width, unsigned int height)
{
    const double left = std::max(0.0, std::floor(std::min(a[0], b[0])) - 2);
    const double right = std::min(static_cast<double>(width), std::ceil(std::max(a[0], b[0])) + 2);
    const double top = std::max(0.0, std::floor(std::min(a[1], b[1])) - 2);
    const double bottom = std::min(static_cast<double>(height), std::ceil(std::max(a[1], b[1])) + 2);
    return right > left && bottom > top ? static_cast<unsigned long>(right-left+bottom-top+2) : 0UL;
}


/* EN: Bound clipped pixel visits and return the conservative color-transfer
 * rectangle. Caller supplies a validated camera and expanded triangles.
 * Only lightweight arithmetic; no generic shader interpreter, color
 * conversion, triangle clipping or pixel iteration on the GPU path.
 * RU: Ограничить работу драйвера расширенным прямоугольником. Без
 * интерпретации шейдера, преобразования цвета, отсечения граней и обхода пикселей. */
inline unsigned long samples(const FvmPreviewCamera &camera, const FvmPreviewVertex *vertices,
    size_t count, unsigned int width, unsigned int height, bool wire, FvmPreviewRect &region)
{
    region.left = region.top = region.right = region.bottom = 0;
    unsigned long total = 0;
    for (size_t i = 0; i < count; i += 3)
    {
        double p[9];
        for (unsigned int j = 0; j < 3; ++j)
        {
            project(camera, vertices[i+j], p+j*3U);
        }
        /* EN: Bound both solid and wire output with a two-pixel margin for
         * vertex arithmetic and one-pixel line rasterization.
         * RU: Ограничить и сплошной вывод, и каркас с запасом два пикселя
         * на арифметику вершин и растеризацию линии шириной один пиксель. */
        const double left = std::max(0.0, std::floor(std::min(p[0], std::min(p[3], p[6]))) - 2);
        const double right = std::min(static_cast<double>(width), std::ceil(std::max(p[0], std::max(p[3], p[6]))) + 2);
        const double top = std::max(0.0, std::floor(std::min(p[1], std::min(p[4], p[7]))) - 2);
        const double bottom = std::min(static_cast<double>(height), std::ceil(std::max(p[1], std::max(p[4], p[7]))) + 2);
        if (right <= left || bottom <= top)
        {
            continue;
        }
        const unsigned int l = static_cast<unsigned int>(left);
        const unsigned int r = static_cast<unsigned int>(right);
        const unsigned int t = static_cast<unsigned int>(top);
        const unsigned int b = static_cast<unsigned int>(bottom);
        if (region.right == region.left)
        {
            region.left = l;
            region.top = t;
            region.right = r;
            region.bottom = b;
        }
        else
        {
            region.left = std::min(region.left, l);
            region.top = std::min(region.top, t);
            region.right = std::max(region.right, r);
            region.bottom = std::max(region.bottom, b);
        }
        const unsigned long bound = wire ?
            line_samples(p, p+3, width, height) + line_samples(p+3, p+6, width, height) +
            line_samples(p+6, p, width, height) :
            static_cast<unsigned long>((right-left)*(bottom-top));
        if (bound > FVM_GRAPHICS_DRAW_MAX_SAMPLES - total)
        {
            return FVM_GRAPHICS_DRAW_MAX_SAMPLES + 1UL;
        }
        total += bound;
    }
    return total;
}


}
#endif

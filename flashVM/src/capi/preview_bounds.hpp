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

/* EN: Validate the five camera fields shared by the host and AVM2.
 * Reject non-finite parameters before converting degrees to rotation rows.
 * RU: Проверить пять параметров камеры для хоста и AVM2. Исключить
 * неконечные значения до преобразования градусов в строки вращения. */
inline bool make_camera(const double *v, FvmPreviewCamera &out)
{
    const double Radians = 3.14159265358979323846 / 180.0;
    if (!(std::fabs(v[0]) <= FVM_PREVIEW_ANGLE && std::fabs(v[1]) <= FVM_PREVIEW_ANGLE &&
          v[2] >= 1 && v[2] <= FVM_PREVIEW_ZOOM &&
          std::fabs(v[3]) <= FVM_PREVIEW_CENTRE && std::fabs(v[4]) <= FVM_PREVIEW_CENTRE))
    {
        return false;
    }
    const double cy = std::cos(v[0]*Radians), sy = std::sin(v[0]*Radians);
    const double cp = std::cos(v[1]*Radians), sp = std::sin(v[1]*Radians);
    FvmPreviewCamera camera = {{{static_cast<float>(cy), 0, static_cast<float>(sy), 0},
        {static_cast<float>(sy*sp), static_cast<float>(cp), static_cast<float>(-cy*sp), 0},
        {static_cast<float>(-sy*cp), static_cast<float>(sp), static_cast<float>(cy*cp), 0}},
        static_cast<float>(v[2]), static_cast<float>(v[3]), static_cast<float>(v[4])};
    out = camera;
    return true;
}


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


/* EN: Accumulate one face from three preprojected points. The exact same
 * clipped margin, area and line estimate are used by both admission paths.
 * RU: Учесть грань по трём готовым точкам, с одинаковым запасом, площадью
 * и оценкой линий в обоих вариантах допуска. */
inline bool add_face(const double *a, const double *b, const double *c,
    unsigned int width, unsigned int height, bool wire, unsigned long &total, FvmPreviewRect &region)
{
    const double left = std::max(0.0, std::floor(std::min(a[0], std::min(b[0], c[0]))) - 2);
    const double right = std::min(static_cast<double>(width), std::ceil(std::max(a[0], std::max(b[0], c[0]))) + 2);
    const double top = std::max(0.0, std::floor(std::min(a[1], std::min(b[1], c[1]))) - 2);
    const double bottom = std::min(static_cast<double>(height), std::ceil(std::max(a[1], std::max(b[1], c[1]))) + 2);
    if (right <= left || bottom <= top)
    {
        return true;
    }
    const unsigned int l = static_cast<unsigned int>(left);
    const unsigned int r = static_cast<unsigned int>(right);
    const unsigned int t = static_cast<unsigned int>(top);
    const unsigned int btm = static_cast<unsigned int>(bottom);
    if (region.right == region.left)
    {
        region.left = l;
        region.top = t;
        region.right = r;
        region.bottom = btm;
    }
    else
    {
        region.left = std::min(region.left, l);
        region.top = std::min(region.top, t);
        region.right = std::max(region.right, r);
        region.bottom = std::max(region.bottom, btm);
    }
    const unsigned long bound = wire ?
        line_samples(a, b, width, height) + line_samples(b, c, width, height) +
        line_samples(c, a, width, height) : static_cast<unsigned long>((right-left)*(bottom-top));
    if (bound > FVM_GRAPHICS_DRAW_MAX_SAMPLES - total)
    {
        return false;
    }
    total += bound;
    return true;
}


/* EN: Bound clipped visits from expanded vertices, including models without
 * worthwhile shared indices. Borrow all checked inputs only for this call.
 * RU: Ограничить отсечённые пробы раскрытых углов, в том числе без общих
 * индексов. Заимствовать проверенные входы только на вызов. */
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
        if (!add_face(p, p+3, p+6, width, height, wire, total, region))
        {
            return FVM_GRAPHICS_DRAW_MAX_SAMPLES + 1UL;
        }
    }
    return total;
}


/* EN: Project the unique_count indexed positions for this camera. Retain
 * one XYZ triple per point in scratch, without changing per-face normals.
 * RU: Спроецировать unique_count позиций для этой камеры. Сохранить одну
 * тройку XYZ на точку в scratch, не меняя нормали граней. */
inline void project_indexed(const FvmPreviewCamera &camera, const FvmPreviewVertex *vertices,
    const uint16_t *first_corners, size_t unique_count, FvmPreviewProjected *scratch)
{
    for (size_t i = 0; i < unique_count; ++i)
    {
        project(camera, vertices[first_corners[i]], scratch[i].values);
    }
}


/* EN: Project each referenced input point once, then use its exact coordinates
 * for each expanded face. The immutable adapter-built map identifies the
 * first corner of every referenced point; scratch contains unique_count slots.
 * No allocation or change to sample admission or readback bounds.
 * RU: Единожды спроецировать каждую используемую вершину, взять те же
 * координаты у всех граней. Неизменная карта указывает первый угол вершины,
 * scratch содержит unique_count точек. Без выделения и изменения допуска. */
inline unsigned long samples_indexed(const FvmPreviewCamera &camera, const FvmPreviewVertex *vertices,
    size_t count, const uint16_t *corner_to_point, const uint16_t *first_corners,
    size_t unique_count, FvmPreviewProjected *scratch, unsigned int width, unsigned int height,
    bool wire, FvmPreviewRect &region)
{
    region.left = region.top = region.right = region.bottom = 0;
    unsigned long total = 0;
    project_indexed(camera,vertices,first_corners,unique_count,scratch);
    for (size_t i = 0; i < count; i += 3)
    {
        if (!add_face(scratch[corner_to_point[i]].values, scratch[corner_to_point[i+1]].values,
            scratch[corner_to_point[i+2]].values, width, height, wire, total, region))
        {
            return FVM_GRAPHICS_DRAW_MAX_SAMPLES + 1UL;
        }
    }
    return total;
}


}
#endif

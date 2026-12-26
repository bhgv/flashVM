/* Copyright (c) 2026 bhgv
 * EN: Clip and project retained triangles with perspective-correct texture weights.
 * RU: Отсекать и проецировать сохраняемые треугольники с перспективными весами текстуры.
 */
#include "graphics_mesh_storage.hpp"
#include "scene3d_device_plane.hpp"
#include "path_geometry_constants.h"
#include <cmath>
#include <climits>
#include <limits>
#include <new>

namespace
{
const unsigned int MaxPolygon = 8; /* EN: Triangle plus five clipping planes. / RU: Треугольник плюс пять плоскостей. */
const double Roundoff = 64 * std::numeric_limits<double>::epsilon(); /* EN: Edge rounding. / RU: Округление на границе. */


/* EN: Retain homogeneous screen position and affine local texture products.
 * RU: Хранить однородную экранную позицию и локально аффинные произведения текстуры. */
struct ClipVertex
{
    double x;             /* EN: Device X numerator. / RU: Числитель X устройства. */
    double y;             /* EN: Device Y numerator. / RU: Числитель Y устройства. */
    double depth;         /* EN: Positive after clipping. / RU: После отсечения положителен. */
    double ut;            /* EN: u times input texture weight. / RU: u умноженное на исходный вес. */
    double vt;            /* EN: v times input texture weight. / RU: v умноженное на исходный вес. */
    double t;             /* EN: Local texture weight. / RU: Локальный вес текстуры. */
    unsigned long index;  /* EN: Original index or ULONG_MAX. / RU: Исходный индекс или ULONG_MAX. */
};


/* EN: Evaluate a local affine row before homogeneous division.
 * RU: Вычислить строку локальной affine до однородного деления. */
double evaluate(const double row[3], const FVM_GraphicsMeshVertex &v)
{
    return row[0] * v.x + row[1] * v.y + row[2];
}


/* EN: Portable finite check (including NaN rejection) and shared work budget.
 * RU: Переносимая проверка конечности (включая NaN) и общий бюджет работы. */
bool finite_value(double v)
{
    return std::fabs(v) <= std::numeric_limits<double>::max();
}


/* EN: Consume work before each generated or visited point.
 * RU: Учесть работу до каждой генерируемой или посещённой точки. */
bool charge(unsigned long &remaining)
{
    if (!remaining)
    {
        return false;
    }
    --remaining;
    return true;
}


/* EN: Positive distances identify the visible halfspace. All five are linear
 * in original local coordinates, so the same intersections interpolate texture products.
 * RU: Положительное расстояние означает видимое полупространство. Все пять линейны
 * в локальных координатах, поэтому теми же пересечениями интерполируются свойства текстуры. */
double distance(const ClipVertex &v, const FVM_PathBounds &viewport, double near_depth,
    unsigned int side)
{
    switch (side)
    {
    case 0:
        return v.depth - near_depth;
    case 1:
        return v.x - viewport.x_min * v.depth;
    case 2:
        return viewport.x_max * v.depth - v.x;
    case 3:
        return v.y - viewport.y_min * v.depth;
    default:
        return viewport.y_max * v.depth - v.y;
    }
}


/* EN: Construct a symmetric intersection, normalizing the distances before
 * computing weights to avoid overflow. Pin the intersected plane exactly.
 * RU: Симметрично вычислить пересечение, нормируя расстояния до весов,
 * чтобы избежать переполнения. Точно закрепить пересечённую плоскость. */
ClipVertex intersection(const ClipVertex &a, const ClipVertex &b, double da, double db,
    const FVM_PathBounds &viewport, double near_depth, unsigned int side)
{
    /* EN: Fix endpoint order by homogeneous position, so both directions
     * of a common clipped edge execute identical fused/non-fused arithmetic.
     * UV weights can differ across faces; they must never determine geometry.
     * RU: Закрепить порядок концов по однородной позиции: оба направления
     * общего ребра выполняют одну fused/non-fused арифметику. Веса UV могут
     * отличаться у граней и не должны влиять на геометрию. */
    const bool reverse = a.x > b.x || (a.x == b.x &&
        (a.y > b.y || (a.y == b.y && a.depth > b.depth)));
    const ClipVertex &first = reverse ? b : a;
    const ClipVertex &last = reverse ? a : b;
    const double d_first = reverse ? db : da, d_last = reverse ? da : db;
    const double scale = std::fabs(d_first) > std::fabs(d_last) ?
        std::fabs(d_first) : std::fabs(d_last);
    const double wa = std::fabs(d_last) / scale, wb = std::fabs(d_first) / scale;
    const double left = wa / (wa + wb), right = wb / (wa + wb);
    ClipVertex v = {
        first.x * left + last.x * right, first.y * left + last.y * right,
        first.depth * left + last.depth * right,
        first.ut * left + last.ut * right, first.vt * left + last.vt * right,
        first.t * left + last.t * right, ULONG_MAX
    };
    if (side == 0)
    {
        v.depth = near_depth;
    }
    else if (side == 1 || side == 2)
    {
        v.x = (side == 1 ? viewport.x_min : viewport.x_max) * v.depth;
    }
    else
    {
        v.y = (side == 3 ? viewport.y_min : viewport.y_max) * v.depth;
    }
    return v;
}


/* EN: A convex polygon gains at most one vertex per halfspace. Reject any
 * arithmetic or capacity failure instead of publishing an incomplete triangle.
 * RU: Выпуклый многоугольник получает не более одной вершины на полупространство.
 * Отклонить ошибку арифметики/ёмкости вместо публикации неполного треугольника. */
FVM_Result clip(const ClipVertex *input, unsigned int count, ClipVertex *output,
    unsigned int &written, const FVM_PathBounds &viewport, double near_depth,
    unsigned int side, unsigned long &remaining)
{
    written = 0;
    if (!count)
    {
        return FVM_OK;
    }
    ClipVertex previous = input[count - 1];
    double a = distance(previous, viewport, near_depth, side);
    if (!finite_value(a))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        if (!charge(remaining))
        {
            return FVM_UNSUPPORTED;
        }
        const ClipVertex &current = input[i];
        const double b = distance(current, viewport, near_depth, side);
        if (!finite_value(b))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if ((a < 0 && b > 0) || (a > 0 && b < 0))
        {
            if (written == MaxPolygon || !charge(remaining))
            {
                return FVM_UNSUPPORTED;
            }
            output[written++] = intersection(previous, current, a, b, viewport, near_depth, side);
        }
        if (b >= 0)
        {
            if (written == MaxPolygon || !charge(remaining))
            {
                return FVM_UNSUPPORTED;
            }
            output[written++] = current;
        }
        previous = current;
        a = b;
    }
    return FVM_OK;
}


/* EN: Accept only floating-point roundoff at viewport boundaries after division.
 * RU: После деления принимать у границ viewport только округление double. */
bool clamp(double &v, double lower, double upper)
{
    if (!finite_value(v))
    {
        return false;
    }
    if (v >= lower && v <= upper)
    {
        return true;
    }
    const double bound = v < lower ? lower : upper;
    const double magnitude = std::fabs(bound) > 1 ? std::fabs(bound) : 1;
    if (std::fabs(v - bound) > Roundoff * magnitude)
    {
        return false;
    }
    v = bound;
    return true;
}


/* EN: Divide once per clipped vertex. Normalize all weights of this polygon
 * by common positive factors, avoiding overflow while preserving UVT ratios.
 * RU: Делить раз на вершину после отсечения. Нормировать все веса полигона
 * общими положительными множителями без переполнения, сохраняя отношения UVT. */
FVM_Result divide(const ClipVertex *input, unsigned int count, unsigned int components,
    const FVM_PathBounds &viewport, FVM_GraphicsMeshVertex *output, unsigned long &remaining)
{
    double min_depth = input[0].depth, max_t = input[0].t;
    for (unsigned int i = 0; i < count; ++i)
    {
        const ClipVertex &v = input[i];
        if (!finite_value(v.depth) || !(v.depth > 0) || !finite_value(v.t) || !(v.t > 0))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (v.depth < min_depth)
        {
            min_depth = v.depth;
        }
        if (v.t > max_t)
        {
            max_t = v.t;
        }
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        if (!charge(remaining))
        {
            return FVM_UNSUPPORTED;
        }
        const ClipVertex &v = input[i];
        FVM_GraphicsMeshVertex &out = output[i];
        out.x = v.x / v.depth;
        out.y = v.y / v.depth;
        out.index = v.index;
        out.u = components ? v.ut / v.t : 0;
        out.v = components ? v.vt / v.t : 0;
        out.t = components ? (v.t / max_t) * (min_depth / v.depth) : 1;
        if (!clamp(out.x, viewport.x_min, viewport.x_max) ||
            !clamp(out.y, viewport.y_min, viewport.y_max) ||
            !(std::fabs(out.u) <= 2 * FVM_PATH_GEOMETRY_MAX_COORDINATE &&
              std::fabs(out.v) <= 2 * FVM_PATH_GEOMETRY_MAX_COORDINATE) ||
            !(out.t >= std::numeric_limits<double>::min() && out.t <= 1))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* EN: Clip and triangulate one source triangle; culling has already taken
 * place in local space and is never reapplied in device space.
 * RU: Отсечь и триангулировать исходный треугольник; culling уже выполнен
 * локально и не применяется повторно в координатах устройства. */
FVM_Result project_triangle(const FVM_GraphicsMeshTriangle &source,
    const FVM_Scene3DPlane &plane, const FVM_PathBounds &viewport, double near_depth,
    unsigned long &remaining, FVM_GraphicsMesh &destination)
{
    ClipVertex polygons[2][MaxPolygon];
    unsigned int count = 3, buffer = 0;
    double max_t = 0;
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (source.vertices[i].t > max_t)
        {
            max_t = source.vertices[i].t;
        }
    }
    if (!(max_t > 0) || !finite_value(max_t))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (!charge(remaining))
        {
            return FVM_UNSUPPORTED;
        }
        const FVM_GraphicsMeshVertex &v = source.vertices[i];
        const double t = v.t / max_t;
        ClipVertex projected = {evaluate(plane.x_numerator, v), evaluate(plane.y_numerator, v),
            evaluate(plane.w, v) + evaluate(plane.scaled_z, v), v.u * t, v.v * t, t, v.index};
        if (!finite_value(projected.x) || !finite_value(projected.y) || !finite_value(projected.depth) ||
            !(t >= std::numeric_limits<double>::min()))
        {
            return FVM_INVALID_ARGUMENT;
        }
        polygons[0][i] = projected;
    }
    for (unsigned int side = 0; side < 5; ++side)
    {
        unsigned int next_count = 0;
        const FVM_Result status = clip(polygons[buffer], count, polygons[1 - buffer],
            next_count, viewport, near_depth, side, remaining);
        if (status != FVM_OK || next_count < 3)
        {
            return status;
        }
        buffer = 1 - buffer;
        count = next_count;
    }
    FVM_GraphicsMeshVertex vertices[MaxPolygon];
    const FVM_Result status = divide(polygons[buffer], count, source.uv_components,
        viewport, vertices, remaining);
    if (status != FVM_OK)
    {
        return status;
    }
    for (unsigned int i = 1; i + 1 < count; ++i)
    {
        if (!charge(remaining))
        {
            return FVM_UNSUPPORTED;
        }
        FVM_GraphicsMeshTriangle triangle = source;
        triangle.vertices[0] = vertices[0];
        triangle.vertices[1] = vertices[i];
        triangle.vertices[2] = vertices[i + 1];
        triangle.uv_components = source.uv_components ? 3 : 0;
        const FVM_GraphicsMeshVertex &a = triangle.vertices[0], &b = triangle.vertices[1], &c = triangle.vertices[2];
        triangle.area2 = fvm_graphics_mesh_edge(a, b, c.x, c.y);
        if (!triangle.area2)
        {
            continue;
        }
        if (destination.triangles.size() >= FVM_GRAPHICS_MESH_MAX_TRIANGLES)
        {
            return FVM_OUT_OF_MEMORY;
        }
        destination.triangles.push_back(triangle);
    }
    return FVM_OK;
}
}


/* EN/RU: See graphics_mesh.h. / См. graphics_mesh.h. */
extern "C" FVM_Result fvm_graphics_mesh_project_device(const FVM_GraphicsMesh *mesh,
    const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
    const FVM_Affine *stage_to_device, const FVM_PathBounds *viewport,
    double near_depth, unsigned long max_work, FVM_GraphicsMesh **out)
try
{
    if (!mesh || !out || !viewport || !finite_value(near_depth) || near_depth <= 0 ||
        !max_work || max_work > FVM_GRAPHICS_MESH_MAX_PROJECT_WORK ||
        !(viewport->x_min >= -FVM_PATH_GEOMETRY_MAX_COORDINATE &&
          viewport->x_max <= FVM_PATH_GEOMETRY_MAX_COORDINATE &&
          viewport->y_min >= -FVM_PATH_GEOMETRY_MAX_COORDINATE &&
          viewport->y_max <= FVM_PATH_GEOMETRY_MAX_COORDINATE &&
          viewport->x_min < viewport->x_max && viewport->y_min < viewport->y_max))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Scene3DPlane plane;
    FVM_Result status = fvm_scene3d_device_plane(world, camera, stage_to_device, plane);
    if (status != FVM_OK)
    {
        return status;
    }
    /* EN: The stack vector releases partial geometry after every failure.
     * RU: Стековый vector освобождает частичную геометрию при любой ошибке. */
    FVM_GraphicsMesh prepared;
    for (size_t i = 0; i < mesh->triangles.size(); ++i)
    {
        status = project_triangle(mesh->triangles[i], plane, *viewport, near_depth,
            max_work, prepared);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_GraphicsMesh *published = new FVM_GraphicsMesh;
    published->triangles.swap(prepared.triangles);
    *out = published;
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}

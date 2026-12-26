/* Copyright (c) 2026 bhgv
 * EN: Verify local homogeneous clipping against independent analytic polygons.
 * RU: Проверить однородное локальное отсечение по аналитическим многоугольникам.
 */
#include "flashvm/scene3d.h"
#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
const FVM_Scene3DCamera Camera = {0, 0, 100};


/* EN: Identify a failed contract. / RU: Назвать нарушенный контракт. */
bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "scene3d clip rectangle: %s\n", description);
    }
    return good;
}


/* EN: Compare independent finite reference values.
 * RU: Сравнить независимые конечные эталонные значения. */
bool near(double first, double second)
{
    return std::fabs(first - second) <= 1e-8;
}


/* EN: Search a clipped polygon without depending on its cyclic start vertex.
 * RU: Найти вершину отсечённого многоугольника независимо от начала обхода. */
bool has(const FVM_Scene3DClippedRect &polygon, double x, double y)
{
    for (unsigned int i = 0; i < polygon.count; ++i)
    {
        if (near(polygon.vertices[i].local_x, x) && near(polygon.vertices[i].local_y, y))
        {
            return true;
        }
    }
    return false;
}


/* EN: Cross-check coordinates against the existing point API and the
 * requested viewport; also check orientation in local space.
 * RU: Сверить координаты со старым API точки и viewport; проверить
 * направление обхода в локальной системе. */
bool verify_polygon(const FVM_Scene3DMatrix &world, const FVM_PathBounds &viewport,
                     double near_depth, const FVM_Scene3DClippedRect &polygon)
{
    if (polygon.count > FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES)
    {
        return false;
    }
    double signed_area = 0;
    for (unsigned int i = 0; i < polygon.count; ++i)
    {
        const FVM_Scene3DClipVertex &v = polygon.vertices[i];
        const FVM_Scene3DClipVertex &next = polygon.vertices[(i + 1) % polygon.count];
        double x, y;
        if (v.depth < near_depth - 1e-8 ||
            v.stage_x < viewport.x_min || v.stage_x > viewport.x_max ||
            v.stage_y < viewport.y_min || v.stage_y > viewport.y_max ||
            fvm_scene3d_project(&world, &Camera, v.local_x, v.local_y, 0, &x, &y) != FVM_OK ||
            !near(x, v.stage_x) || !near(y, v.stage_y))
        {
            return false;
        }
        signed_area += v.local_x * next.local_y - next.local_x * v.local_y;
    }
    return signed_area >= 0;
}


/* EN: For an identity world, stage clipping is exactly local clipping.
 * RU: Для единичной матрицы отсечение сцены совпадает с локальным. */
bool flat()
{
    const FVM_Affine affine = {1, 0, 0, 1, 0, 0};
    FVM_Scene3DMatrix world;
    const FVM_PathBounds local = {-10, -10, 10, 10};
    const FVM_PathBounds viewport = {-2, -3, 4, 5};
    const FVM_PathBounds outside = {50, 50, 60, 60};
    const FVM_PathBounds single = {1, 2, 1, 2};
    FVM_Scene3DClippedRect polygon;
    return check(fvm_scene3d_from_affine(&affine, &world) == FVM_OK &&
        fvm_scene3d_clip_rect(&world, &Camera, &local, &viewport, 0.1, &polygon) == FVM_OK &&
        polygon.count == 4 && has(polygon, -2, -3) && has(polygon, 4, -3) &&
        has(polygon, 4, 5) && has(polygon, -2, 5) &&
        verify_polygon(world, viewport, 0.1, polygon) &&
        fvm_scene3d_clip_rect(&world, &Camera, &outside, &viewport, 0.1, &polygon) == FVM_OK &&
        polygon.count == 0 &&
        fvm_scene3d_clip_rect(&world, &Camera, &single, &viewport, 0.1, &polygon) == FVM_OK &&
        polygon.count == 1 && has(polygon, 1, 2), "flat, empty and degenerate cases");
}


/* EN: Depth=x; stage x=1+2/x and stage y=y/x. Rectangle crosses the
 * eye and near plane, then viewport cuts it to a six-vertex local polygon.
 * RU: Depth=x; сцена x=1+2/x, y=y/x. Прямоугольник пересекает глаз
 * и near plane, затем viewport оставляет локальный шестиугольник. */
bool crossing()
{
    const FVM_Scene3DMatrix world = {{
        1, 0, 100, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        2, 0, -100, 1
    }};
    const FVM_PathBounds local = {-1, -2, 4, 2};
    const FVM_PathBounds wide = {0, -5, 10, 5};
    const FVM_PathBounds viewport = {0, -1, 3, 1};
    const FVM_PathBounds behind = {-4, -2, -1, 2};
    FVM_Scene3DClippedRect polygon;
    FVM_PathBounds plain;
    if (!check(fvm_scene3d_project_bounds(&world, &Camera, &local, &plain) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_rect(&world, &Camera, &local, &wide, 0.5, &polygon) == FVM_OK &&
        polygon.count == 4 && has(polygon, 0.5, -2) && has(polygon, 0.5, 2) &&
        has(polygon, 4, -2) && has(polygon, 4, 2) &&
        verify_polygon(world, wide, 0.5, polygon), "near-plane crossing"))
    {
        return false;
    }
    return check(fvm_scene3d_clip_rect(&world, &Camera, &local, &viewport, 0.5, &polygon) == FVM_OK &&
        polygon.count == 6 && has(polygon, 1, -1) && has(polygon, 2, -2) &&
        has(polygon, 4, -2) && has(polygon, 4, 2) && has(polygon, 2, 2) && has(polygon, 1, 1) &&
        verify_polygon(world, viewport, 0.5, polygon) &&
        fvm_scene3d_clip_rect(&world, &Camera, &behind, &viewport, 0.5, &polygon) == FVM_OK &&
        polygon.count == 0, "six vertices and entirely hidden rectangle");
}


/* EN: Edge-on/collapsed source planes can project finite line segments.
 * Test winding, nonfinite parameters and unchanged outputs on error.
 * RU: Вырожденная исходная плоскость может проецироваться в конечный
 * отрезок. Проверить обход, нечисловые параметры и атомарность ошибок. */
bool collapsed_and_errors()
{
    const FVM_Scene3DMatrix world = {{
        0, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        2, 0, 0, 1
    }};
    const FVM_PathBounds local = {-1, -2, 4, 2};
    const FVM_PathBounds viewport = {0, -1, 3, 1};
    const FVM_PathBounds bad = {3, 0, 2, 1};
    FVM_Scene3DClippedRect polygon;
    if (!check(fvm_scene3d_clip_rect(&world, &Camera, &local, &viewport, 0.5, &polygon) == FVM_OK &&
        polygon.count == 4 && has(polygon, -1, -1) && has(polygon, 4, 1) &&
        verify_polygon(world, viewport, 0.5, polygon), "collapsed source plane"))
    {
        return false;
    }
    for (unsigned int i = 0; i < polygon.count; ++i)
    {
        if (!check(near(polygon.vertices[i].stage_x, 2), "collapsed projected x"))
        {
            return false;
        }
    }
    polygon.count = 8;
    polygon.vertices[0].local_x = 123;
    polygon.vertices[8].stage_y = 456;
    return check(fvm_scene3d_clip_rect(&world, &Camera, &local, &viewport, 0, &polygon) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_rect(&world, &Camera, &local, &viewport, std::numeric_limits<double>::quiet_NaN(), &polygon) ==
            FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_rect(&world, &Camera, &bad, &viewport, 0.5, &polygon) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_rect(&world, &Camera, &local, &bad, 0.5, &polygon) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_rect(0, &Camera, &local, &viewport, 0.5, &polygon) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_rect(&world, &Camera, &local, &viewport, 0.5, 0) == FVM_INVALID_ARGUMENT &&
        polygon.count == 8 && polygon.vertices[0].local_x == 123 && polygon.vertices[8].stage_y == 456,
        "failure-atomic output and validation");
}
}


int main()
{
    return flat() && crossing() && collapsed_and_errors() ? 0 : 1;
}

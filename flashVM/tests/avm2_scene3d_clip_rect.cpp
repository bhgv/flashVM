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

/* EN: Test a point against the final convex polygon in local space.
 * RU: Проверить точку по конечному выпуклому многоугольнику в локальной системе. */
bool inside(const FVM_Scene3DClippedRect &polygon, double x, double y)
{
    if (polygon.count < 3)
    {
        return false;
    }
    for (unsigned int i = 0; i < polygon.count; ++i)
    {
        const FVM_Scene3DClipVertex &a = polygon.vertices[i];
        const FVM_Scene3DClipVertex &b = polygon.vertices[(i + 1) % polygon.count];
        if ((b.local_x - a.local_x) * (y - a.local_y) -
            (b.local_y - a.local_y) * (x - a.local_x) < -1e-8)
        {
            return false;
        }
    }
    return true;
}


/* EN: Independent point membership on a fractional grid with nontrivial
 * homogeneous W and varying depth. Compare each sample with local polygon
 * containment, not just bounding rectangles.
 * RU: Независимая проверка принадлежности дробных точек с нетривиальным W
 * и меняющейся глубиной. Сравнить каждую точку с многоугольником, не с AABB. */
bool grid()
{
    const FVM_Scene3DMatrix world = {{
        1, 0.125f, 40, 0.01f,
        -0.5f, 1, -20, -0.02f,
        0, 0, 1, 0,
        0, -0.5f, -75, 1
    }};
    const FVM_PathBounds local = {-4, -3, 6, 5};
    const FVM_PathBounds viewport = {-3, -4, 4, 4};
    const double near_depth = 0.2;
    FVM_Scene3DClippedRect polygon;
    if (!check(fvm_scene3d_clip_rect(&world, &Camera, &local, &viewport, near_depth, &polygon) == FVM_OK &&
        polygon.count >= 3 && verify_polygon(world, viewport, near_depth, polygon), "homogeneous grid polygon"))
    {
        return false;
    }
    unsigned int admitted = 0, rejected = 0;
    for (unsigned int i = 0; i < 53; ++i)
    {
        for (unsigned int j = 0; j < 47; ++j)
        {
            const double x = -4 + (i + 0.37) * 10 / 53;
            const double y = -3 + (j + 0.61) * 8 / 47;
            const double w = world.values[3] * x + world.values[7] * y + 1;
            const double z = (40 * x - 20 * y - 75) / 100;
            const double depth = w + z;
            bool expected = false;
            if (depth >= near_depth)
            {
                const double sx = (x - y * 0.5) / depth;
                const double sy = (x * 0.125 + y - 0.5) / depth;
                expected = sx >= viewport.x_min && sx <= viewport.x_max &&
                           sy >= viewport.y_min && sy <= viewport.y_max;
            }
            if (!check(inside(polygon, x, y) == expected, "independent grid membership"))
            {
                return false;
            }
            if (expected)
            {
                ++admitted;
            }
            else
            {
                ++rejected;
            }
        }
    }
    return check(admitted > 50 && rejected > 50, "both visible and clipped grid samples");
}

/* EN: All five clipping half-planes can cut a rectangle corner, reaching
 * the public capacity of nine vertices without dynamic allocation.
 * RU: Все пять полуплоскостей могут отсечь по углу, достигая публичной
 * ёмкости девяти вершин без динамического выделения. */
bool full_capacity()
{
    const FVM_Scene3DMatrix world = {{
        0.945f, -0.6128f, -11.72f, 0,
        0.6128f, 0.945f, -24.50f, 0,
        0, 0, 1, 0,
        -0.0584f, -0.3922f, 18.29f, 1
    }};
    const FVM_PathBounds square = {-1, -1, 1, 1};
    const double near_depth = 0.9834;
    FVM_Scene3DClippedRect polygon;
    const double expected[9][2] = {
        {-1, 0.9071428649995077}, {-1, -0.8066884608720823}, {-0.9141097060394794, -1},
        {0.12424660627648221, -1}, {1, -0.08671430267655145}, {1, 0.20878994471479517},
        {0.8327073702649954, 0.41594572708835686}, {-0.3882251690106955, 1}, {-0.7770379537651337, 1}
    };
    if (!check(fvm_scene3d_clip_rect(&world, &Camera, &square, &square, near_depth, &polygon) == FVM_OK &&
        polygon.count == FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES &&
        verify_polygon(world, square, near_depth, polygon), "nine vertices at fixed capacity"))
    {
        return false;
    }
    for (unsigned int i = 0; i < FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES; ++i)
    {
        if (!check(has(polygon, expected[i][0], expected[i][1]), "independent nine-vertex coordinates"))
        {
            return false;
        }
    }
    return true;
}
}


int main()
{
    return flat() && crossing() && collapsed_and_errors() && grid() && full_capacity() ? 0 : 1;
}

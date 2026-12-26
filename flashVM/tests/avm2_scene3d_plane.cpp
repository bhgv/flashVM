/* Copyright (c) 2026 bhgv
 * EN: Check the prepared plane ABI against analytical and point-by-point references.
 * RU: Проверить ABI подготовленной плоскости по аналитическим и поточечным эталонам.
 */
#include "flashvm/scene3d.h"
#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
const FVM_Scene3DCamera Camera = {100, 150, 250};


/* EN: Report the contract that failed. / RU: Сообщить нарушенный контракт. */
bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "scene3d plane: %s\n", description);
    }
    return good;
}


/* EN: Absolute comparison for this finite range of stage pixels.
 * RU: Абсолютное сравнение для данного конечного диапазона пикселей сцены. */
bool near(double first, double second)
{
    return std::fabs(first - second) < 1e-8;
}


/* EN: Build a tilted plane with a collapsed Z axis: depth=2+x/500.
 * RU: Создать наклонную плоскость со сжатой осью Z: глубина=2+x/500. */
FVM_Scene3DMatrix tilted()
{
    const FVM_Scene3DMatrix world = {{
        1, 0, 0.5f, 0,
        0, 1, 0, 0,
        0, 0, 0, 0,
        220, 270, 250, 1
    }};
    return world;
}


/* EN: Compare prepared coordinates with an independent analytical formula
 * and the existing 3D point API across the entire sample grid.
 * RU: Сравнить подготовленные координаты с независимой аналитической
 * формулой и прежним API точек 3D на всей сетке выборок. */
bool sample_grid()
{
    FVM_Scene3DMatrix world = tilted();
    FVM_Scene3DPlane plane;
    if (!check(fvm_scene3d_plane_prepare(&world, &Camera, &plane) == FVM_OK,
               "collapsed local Z is allowed"))
    {
        return false;
    }
    for (int i = -10; i <= 10; ++i)
    {
        for (int j = -8; j <= 8; ++j)
        {
            const double x = i * 43.25, y = j * 7.5;
            const double z = 1 + x / 500;
            const double d = 1 + z;
            const double expected_x = (220 + x + Camera.x * z) / d;
            const double expected_y = (270 + y + Camera.y * z) / d;
            double px, py, old_x, old_y, lx, ly;
            if (!check(fvm_scene3d_plane_project(&plane, x, y, &px, &py) == FVM_OK &&
                near(px, expected_x) && near(py, expected_y) &&
                fvm_scene3d_project(&world, &Camera, x, y, 0, &old_x, &old_y) == FVM_OK &&
                near(px, old_x) && near(py, old_y) &&
                fvm_scene3d_plane_unproject(&plane, px, py, &lx, &ly) == FVM_OK &&
                near(lx, x) && near(ly, y) &&
                fvm_scene3d_unproject(&world, &Camera, px, py, &old_x, &old_y) == FVM_OK &&
                near(lx, old_x) && near(ly, old_y), "analytical grid and legacy point cross-check"))
            {
                return false;
            }
        }
    }

    /* EN: Modify the source after preparation: the plane is independent.
     * RU: Изменить источник после подготовки: плоскость независима. */
    world.values[12] = -999;
    double x, y;
    return check(fvm_scene3d_plane_project(&plane, 40, -20, &x, &y) == FVM_OK &&
        near(x, 368 / 2.08) && near(y, 412 / 2.08), "independent copied plane");
}


/* EN: Use nontrivial homogeneous W, reflection and fractional coordinates.
 * RU: Использовать нетривиальное однородное W, отражение и дробные координаты. */
bool homogeneous()
{
    FVM_Scene3DMatrix world = tilted();
    world.values[0] = -2;
    world.values[3] = 0.125f;
    world.values[7] = -0.0625f;
    world.values[15] = 1.25f;
    FVM_Scene3DPlane plane;
    double x, y, gx, gy, lx, ly;
    return check(fvm_scene3d_plane_prepare(&world, &Camera, &plane) == FVM_OK &&
        fvm_scene3d_plane_project(&plane, 8, 4, &x, &y) == FVM_OK &&
        near(x, (204 + 100 * 1.016) / 3.016) &&
        near(y, (274 + 150 * 1.016) / 3.016) &&
        fvm_scene3d_project(&world, &Camera, 8, 4, 0, &gx, &gy) == FVM_OK &&
        near(gx, x) && near(gy, y) &&
        fvm_scene3d_plane_unproject(&plane, x, y, &lx, &ly) == FVM_OK &&
        near(lx, 8) && near(ly, 4), "nontrivial homogeneous fourth row");
}


/* EN: Verify exact rectangle extrema, containment of interior samples, and
 * rejection of the horizon without publishing a misleading finite bound.
 * RU: Проверить точные экстремумы прямоугольника, внутренние выборки и
 * отказ при горизонте без публикации ложных конечных границ. */
bool bounds()
{
    const FVM_Scene3DMatrix world = tilted();
    FVM_Scene3DPlane plane;
    if (fvm_scene3d_plane_prepare(&world, &Camera, &plane) != FVM_OK)
    {
        return false;
    }
    FVM_PathBounds box = {0, 0, 100, 50};
    if (!check(fvm_scene3d_plane_bounds(&plane, &box, &box) == FVM_OK &&
        near(box.x_min, 160) && near(box.y_min, 450 / 2.2) &&
        near(box.x_max, 200) && near(box.y_max, 235), "analytical rectangle extrema and output alias"))
    {
        return false;
    }
    for (int ix = 0; ix <= 20; ++ix)
    {
        for (int iy = 0; iy <= 20; ++iy)
        {
            double x, y;
            if (!check(fvm_scene3d_plane_project(&plane, ix * 5, iy * 2.5, &x, &y) == FVM_OK &&
                x + 1e-8 >= box.x_min && x - 1e-8 <= box.x_max &&
                y + 1e-8 >= box.y_min && y - 1e-8 <= box.y_max, "rectangle contains dense samples"))
            {
                return false;
            }
        }
    }
    const FVM_PathBounds crossing = {-1100, 0, -900, 20};
    const FVM_PathBounds hidden = {-1200, 0, -1000, 20};
    const FVM_PathBounds eye = {-1000, 0, -1000, 20};
    const FVM_PathBounds invalid = {1, 0, 0, 20};
    const FVM_PathBounds point = {0, 0, 0, 0};
    FVM_PathBounds out = {1, 2, 3, 4};
    return check(fvm_scene3d_plane_bounds(&plane, &crossing, &out) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_bounds(&plane, &hidden, &out) == FVM_NOT_FOUND &&
        fvm_scene3d_plane_bounds(&plane, &eye, &out) == FVM_NOT_FOUND &&
        fvm_scene3d_plane_bounds(&plane, &invalid, &out) == FVM_INVALID_ARGUMENT &&
        out.x_min == 1 && out.y_min == 2 && out.x_max == 3 && out.y_max == 4 &&
        fvm_scene3d_plane_bounds(&plane, &point, &out) == FVM_OK &&
        near(out.x_min, 160) && near(out.x_max, 160) &&
        near(out.y_min, 210) && near(out.y_max, 210), "hidden/crossing/point rectangle and unchanged errors");
}


/* EN: Forward bounds remain meaningful for an edge-on plane even though
 * inverse area preparation rejects it.
 * RU: Прямые границы имеют смысл и для плоскости с ребра, хотя обратная
 * подготовка площади её отклоняет. */
bool forward_bounds()
{
    FVM_Scene3DMatrix world = tilted();
    world.values[0] = 0;
    world.values[12] = 100;
    const FVM_PathBounds box = {0, 0, 100, 50};
    FVM_PathBounds out = {1, 2, 3, 4};
    FVM_Scene3DPlane plane;
    return check(fvm_scene3d_plane_prepare(&world, &Camera, &plane) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_project_bounds(&world, &Camera, &box, &out) == FVM_OK &&
        near(out.x_min, 100) && near(out.x_max, 100) &&
        near(out.y_min, 450 / 2.2) && near(out.y_max, 235),
        "forward bounds of a collapsed visible plane");
}


/* EN: Check singular, hidden and nonfinite inputs, plus an inverse ray
 * parallel to the tilted plane. Failed operations keep all output slots.
 * RU: Проверить вырождение, скрытые и нечисловые входы, а также обратный
 * луч, параллельный наклонной плоскости. При отказе выходы сохраняются. */
bool invalid()
{
    FVM_Scene3DMatrix world = tilted();
    FVM_Scene3DPlane plane;
    if (fvm_scene3d_plane_prepare(&world, &Camera, &plane) != FVM_OK)
    {
        return false;
    }
    const FVM_Scene3DCamera bad = {100, 150, 0};
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    FVM_Scene3DMatrix edge = world;
    edge.values[0] = 0;
    edge.values[12] = 100;
    double x = 7, y = -2;
    if (!check(fvm_scene3d_plane_prepare(&edge, &Camera, &plane) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_prepare(&world, &bad, &plane) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_prepare(0, &Camera, &plane) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_project(&plane, -1000, 0, &x, &y) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_project(&plane, -1001, 0, &x, &y) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_project(&plane, -1000 + 1e-12, 0, &x, &y) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_project(&plane, inf, 0, &x, &y) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_project(&plane, 0, 0, &x, &x) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_unproject(&plane, 600, 150, &x, &y) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_unproject(&plane, 700, 150, &x, &y) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_unproject(&plane, nan, 0, &x, &y) == FVM_INVALID_ARGUMENT &&
        x == 7 && y == -2 &&
        fvm_scene3d_plane_project(&plane, 0, 0, &x, &y) == FVM_OK &&
        near(x, 160) && near(y, 210), "invalid plane and inverse preserve outputs"))
    {
        return false;
    }
    FVM_Scene3DPlane corrupted = plane;
    corrupted.x_numerator[0] = nan;
    world.values[15] = std::numeric_limits<float>::infinity();
    return check(fvm_scene3d_plane_prepare(&world, &Camera, &plane) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_plane_project(&corrupted, 0, 0, &x, &y) == FVM_INVALID_ARGUMENT &&
        near(x, 160) && near(y, 210), "nonfinite source/prepared input");
}
}


/* EN: Fail the executable on any contract violation.
 * RU: Завершить программу с ошибкой при любом нарушении контракта. */
int main()
{
    return sample_grid() && homogeneous() && bounds() && forward_bounds() && invalid() ? 0 : 1;
}

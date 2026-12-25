/* Copyright (c) 2026 bhgv
 * EN: Exercise the spatial matrix C ABI from a C90 translation unit.
 * RU: Проверить пространственный ABI из единицы трансляции C90.
 */
#include "flashvm/scene3d.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>


/* EN: Compare projected pixel coordinates with a small numeric tolerance.
 * RU: Сравнить проекцию пикселей с небольшим числовым допуском. */
static int near(double a, double b)
{
    return fabs(a - b) < 1e-8;
}


/* EN: Require correct mixed hierarchy, inverse picking and preserved outputs on failure.
 * RU: Проверить смешанную иерархию, обратный выбор и сохранение выходов при отказе. */
int main(void)
{
    FVM_Affine planar = {2, 0, 0, 3, 10.25, -5.5};
    FVM_Affine translation = {1, 0, 0, 1, 2, 3};
    FVM_Scene3DMatrix parent, local, world, relative, saved;
    FVM_Scene3DCamera camera = {100, 50, 100};
    double x = 0, y = 0, recovered_x = 0, recovered_y = 0;
    if (fvm_scene3d_from_affine(&planar, &parent) != FVM_OK ||
        fvm_scene3d_from_affine(&translation, &local) != FVM_OK)
    {
        return 1;
    }
    parent.values[14] = 100;
    if (fvm_scene3d_compose(&parent, &local, &world) != FVM_OK ||
        fvm_scene3d_relative(&world, &parent, &relative) != FVM_OK ||
        !near(relative.values[12], 2) || !near(relative.values[13], 3) ||
        fvm_scene3d_project(&world, &camera, 1.25, -2.5, 0, &x, &y) != FVM_OK ||
        !near(x, 58.375) || !near(y, 23) ||
        fvm_scene3d_unproject(&world, &camera, x, y, &recovered_x, &recovered_y) != FVM_OK ||
        !near(recovered_x, 1.25) || !near(recovered_y, -2.5))
    {
        fprintf(stderr, "scene projection %.9f %.9f, inverse %.9f %.9f\n", x, y, recovered_x, recovered_y);
        return 1;
    }
    /* EN: Exercise in-place composition and relative transforms.
     * RU: Проверить композицию и относительное преобразование на месте. */
    saved = world;
    if (fvm_scene3d_compose(&parent, &local, &local) != FVM_OK ||
        memcmp(&saved, &local, sizeof(local)) ||
        fvm_scene3d_relative(&local, &parent, &local) != FVM_OK ||
        !near(local.values[12], 2) || !near(local.values[13], 3))
    {
        return 1;
    }
    /* EN: Inverse picking works for collapsed depth, but relative transform needs invertibility.
     * RU: Обратный выбор работает при схлопнутой глубине, относительная матрица требует обратимости. */
    world.values[10] = 0;
    if (fvm_scene3d_unproject(&world, &camera, x, y, &recovered_x, &recovered_y) != FVM_OK ||
        !near(recovered_x, 1.25) || !near(recovered_y, -2.5) ||
        fvm_scene3d_relative(&local, &world, &saved) != FVM_INVALID_ARGUMENT)
    {
        return 1;
    }
    /* EN: Both destinations keep their prior values with singular, behind-eye and aliased results.
     * RU: Оба выхода неизменны при вырождении, скрытии за глазом и совпадении выходов. */
    world.values[14] = -100;
    x = 17;
    y = -21;
    if (fvm_scene3d_project(&world, &camera, 0, 0, 0, &x, &y) != FVM_INVALID_ARGUMENT ||
        fvm_scene3d_unproject(&world, &camera, 10, 20, &x, &y) != FVM_INVALID_ARGUMENT ||
        x != 17 || y != -21 ||
        fvm_scene3d_project(&world, &camera, 0, 0, 0, &x, &x) != FVM_INVALID_ARGUMENT ||
        fvm_scene3d_unproject(&world, &camera, 10, 20, &x, &x) != FVM_INVALID_ARGUMENT || x != 17)
    {
        return 1;
    }
    /* EN: Check matrix overflow and nulls, preserve the complete destination matrix.
     * RU: Проверить переполнение и null, сохранить полную выходную матрицу. */
    local = saved;
    planar.xx = DBL_MAX;
    if (fvm_scene3d_from_affine(&planar, &local) != FVM_INVALID_ARGUMENT ||
        fvm_scene3d_from_affine(0, &local) != FVM_INVALID_ARGUMENT ||
        fvm_scene3d_compose(&world, 0, &local) != FVM_INVALID_ARGUMENT ||
        fvm_scene3d_relative(0, &world, &local) != FVM_INVALID_ARGUMENT ||
        memcmp(&local, &saved, sizeof(local)))
    {
        return 1;
    }
    world = saved;
    camera.focal = 0;
    if (fvm_scene3d_project(&world, &camera, 1, 2, 3, &x, &y) != FVM_INVALID_ARGUMENT ||
        fvm_scene3d_unproject(&world, &camera, 1, 2, &x, &y) != FVM_INVALID_ARGUMENT ||
        x != 17 || y != -21)
    {
        return 1;
    }
    puts("PASS C90 scene3d ABI, hierarchy, projection, inverse plane, aliasing and errors");
    return 0;
}

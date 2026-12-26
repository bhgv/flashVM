/* Copyright (c) 2026 bhgv
 * EN: Project and pick a tilted plane without creating a VM.
 * RU: Спроецировать наклонную плоскость и выполнить выбор точки без создания ВМ.
 */
#include "flashvm/scene3d.h"
#include <math.h>
#include <stdio.h>

int main(void)
{
    const FVM_Scene3DMatrix world = {{
        1, 0, 0.5f, 0,
        0, 1, 0, 0,
        0, 0, 0, 0,
        220, 270, 250, 1
    }};
    const FVM_Scene3DCamera camera = {100, 150, 250};
    const FVM_PathBounds local = {0, 0, 100, 50};
    FVM_Scene3DPlane plane;
    FVM_PathBounds stage;
    double sx, sy, x, y;

    /* EN: Prepare once, reuse for bounds and many points.
     * RU: Подготовить один раз, использовать для границ и множества точек. */
    if (fvm_scene3d_plane_prepare(&world, &camera, &plane) != FVM_OK ||
        fvm_scene3d_plane_bounds(&plane, &local, &stage) != FVM_OK ||
        fvm_scene3d_plane_project(&plane, 40, 20, &sx, &sy) != FVM_OK ||
        fvm_scene3d_plane_unproject(&plane, sx, sy, &x, &y) != FVM_OK)
    {
        return 1;
    }
    if (fabs(x - 40) > 1e-8 || fabs(y - 20) > 1e-8)
    {
        return 2;
    }
    printf("stage bounds %.3f %.3f %.3f %.3f\n", stage.x_min, stage.y_min, stage.x_max, stage.y_max);
    printf("stage point %.3f %.3f\nlocal point %.3f %.3f\n", sx, sy, x, y);
    return 0;
}

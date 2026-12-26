/* Copyright (c) 2026 bhgv
 * EN: Project and clip a filled path directly in host device coordinates.
 * RU: Спроецировать и отсечь путь заливки сразу в координатах устройства.
 */
#include "flashvm/scene3d.h"
#include <stdio.h>
#include <math.h>


int main(void)
{
    /* EN: Depth=x; stage x=1+2/x, stage y=y/x.
     * RU: Depth=x; сцена x=1+2/x, y=y/x. */
    const FVM_Scene3DMatrix world = {{
        1, 0, 100, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        2, 0, -100, 1
    }};
    const FVM_Scene3DCamera camera = {0, 0, 100};
    /* EN: Host x'=2*x+7, y'=3*y+11. / RU: Преобразование хоста. */
    const FVM_Affine view = {2, 0, 0, 3, 7, 11};
    const FVM_PathBounds viewport = {7, 8, 13, 14};
    const double x[4] = {-1, 4, 4, -1}, y[4] = {-2, -2, 2, 2};
    FVM_Path *local = NULL, *projected = NULL;
    FVM_PathBounds bounds;
    FVM_PathCommand command;
    size_t i;
    int hit = 0, status = 1;

    /* EN: Open contours are implicitly closed for fill.
     * RU: Открытые контуры замыкаются автоматически для заливки. */
    if (fvm_path_create(&local) != FVM_OK)
    {
        goto done;
    }
    for (i = 0; i < 4; ++i)
    {
        command.verb = i ? FVM_PATH_LINE : FVM_PATH_MOVE;
        command.x[0] = x[i];
        command.y[0] = y[i];
        command.x[1] = command.y[1] = command.x[2] = command.y[2] = 0;
        if (fvm_path_add(local, &command) != FVM_OK)
        {
            goto done;
        }
    }

    /* EN: Clip before division, bound approximation and work.
     * RU: Отсечь до деления, ограничить приближение и объём работы. */
    if (fvm_scene3d_project_fill_path_device(&world, &camera, &view, local, &viewport,
        0.5, 0.01, FVM_SCENE3D_PROJECTED_PATH_MAX_WORK, &projected) != FVM_OK ||
        fvm_path_count(projected) != 7 || fvm_path_bounds(projected, &bounds) != FVM_OK ||
        fvm_path_hit_test(projected, 11, 11, 0, 0, &hit) != FVM_OK || !hit)
    {
        goto done;
    }
    printf("vertices %lu\n", (unsigned long)(fvm_path_count(projected) - 1));
    printf("device %.3f %.3f %.3f %.3f\n", bounds.x_min, bounds.y_min, bounds.x_max, bounds.y_max);
    printf("hit %d\n", hit);
    status = fabs(bounds.x_min - 10) <= 1e-8 && fabs(bounds.y_min - 8) <= 1e-8 &&
        fabs(bounds.x_max - 13) <= 1e-8 && fabs(bounds.y_max - 14) <= 1e-8 ? 0 : 1;

done:
    /* EN: Both paths have independent ownership. / RU: Пути независимы. */
    fvm_path_destroy(projected);
    fvm_path_destroy(local);
    return status;
}

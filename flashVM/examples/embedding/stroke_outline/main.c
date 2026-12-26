/* Copyright (c) 2026 bhgv
 * EN: Expand, project and query a stroke without VM or raster backend.
 * RU: Развернуть, спроецировать и проверить обводку без VM или raster backend.
 */
#include "flashvm/stroke_outline.h"
#include "flashvm/scene3d.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    FVM_Path *line = NULL, *outline = NULL, *projected = NULL;
    FVM_PathCommand cmd;
    FVM_Scene3DMatrix world = {{1,0,1,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
    FVM_Scene3DCamera camera = {0, 0, 100};
    FVM_Affine device = {1, 0, 0, 1, 40, 30};
    FVM_PathBounds viewport = {0, 0, 128, 80};
    FVM_Result result;
    int hit = 0;

    /* EN: Make an open horizontal centerline. / RU: Создать открытую горизонтальную линию. */
    memset(&cmd, 0, sizeof(cmd));
    result = fvm_path_create(&line);
    cmd.verb = FVM_PATH_MOVE;
    if (result == FVM_OK)
    {
        result = fvm_path_add(line, &cmd);
    }
    cmd.verb = FVM_PATH_LINE;
    cmd.x[0] = 100;
    if (result == FVM_OK)
    {
        result = fvm_path_add(line, &cmd);
    }
    /* EN: Expand in the local plane; do not stroke the projected polygon.
     * RU: Развернуть в локальной плоскости; не обводить итоговый полигон. */
    if (result == FVM_OK)
    {
        result = fvm_path_stroke_outline(line, 12, FVM_PATH_STROKE_CAP_BUTT,
            FVM_PATH_STROKE_CAP_SQUARE, FVM_PATH_STROKE_JOIN_MITER, 3,
            0.03125, FVM_PATH_STROKE_OUTLINE_MAX_WORK, &outline);
    }
    if (result == FVM_OK)
    {
        result = fvm_scene3d_project_fill_path_device(&world, &camera, &device,
            outline, &viewport, 1e-6, 0.125, FVM_SCENE3D_PROJECTED_PATH_MAX_WORK, &projected);
    }
    if (result == FVM_OK)
    {
        result = fvm_path_hit_test(projected, 70, 30, 0, 0, &hit);
    }
    if (result == FVM_OK)
    {
        printf("projected stroke interior: %d\n", hit);
    }
    fvm_path_destroy(projected);
    fvm_path_destroy(outline);
    fvm_path_destroy(line);
    return result == FVM_OK && hit ? 0 : 1;
}

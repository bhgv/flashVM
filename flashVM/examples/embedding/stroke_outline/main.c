/* Copyright (c) 2026 bhgv
 * EN: Expand, project and query a stroke without VM or raster backend.
 * RU: Развернуть, спроецировать и проверить обводку без VM или raster backend.
 */
#include "flashvm/stroke_outline.h"
#include "flashvm/scene3d.h"
#include <stdio.h>
#include <string.h>

/* EN: Compare local and screen pens; return nonzero on any failed query.
 * RU: Сравнить локальное и экранное перо; ненулевой код при ошибке. */
int main(void)
{
    FVM_Path *line = NULL, *outline = NULL, *projected = NULL;
    FVM_Path *axis = NULL, *screen = NULL; /* EN: Owned screen paths. / RU: Собственные экранные пути. */
    FVM_PathCommand cmd;
    FVM_Scene3DMatrix world = {{1,0,1,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
    FVM_Scene3DCamera camera = {0, 0, 100};
    FVM_Affine device = {1, 0, 0, 1, 40, 30};
    FVM_PathBounds viewport = {0, 0, 128, 80};
    FVM_Result result;
    int hit = 0, normal_edge = -1, screen_edge = -1;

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
    /* EN: Unlike local width, project the centerline first for a screen pen.
     * RU: В отличие от локальной ширины, для экранного пера сначала проецировать ось. */
    if (result == FVM_OK)
    {
        result = fvm_scene3d_project_centerline_device(&world, &camera, &device,
            line, &viewport, 1e-6, 0.125, FVM_SCENE3D_PROJECTED_PATH_MAX_WORK, &axis);
    }
    if (result == FVM_OK)
    {
        result = fvm_path_stroke_outline(axis, 12, FVM_PATH_STROKE_CAP_BUTT,
            FVM_PATH_STROKE_CAP_SQUARE, FVM_PATH_STROKE_JOIN_MITER, 3,
            0.03125, FVM_PATH_STROKE_OUTLINE_MAX_WORK, &screen);
    }
    /* EN: At (80,35) the projected local half-width is 3.6, screen half-width 6.
     * RU: В (80,35) локальная полуширина в проекции 3.6, экранная 6. */
    if (result == FVM_OK)
    {
        result = fvm_path_hit_test(projected, 80, 35, 0, 0, &normal_edge);
    }
    if (result == FVM_OK)
    {
        result = fvm_path_hit_test(screen, 80, 35, 0, 0, &screen_edge);
    }
    if (result == FVM_OK)
    {
        printf("normal/screen edge: %d/%d\n", normal_edge, screen_edge);
    }
    /* EN: Free both extra paths after the comparisons, even on failure.
     * RU: Освободить оба дополнительных пути после сравнения даже при ошибке. */
    fvm_path_destroy(screen);
    fvm_path_destroy(axis);
    fvm_path_destroy(projected);
    fvm_path_destroy(outline);
    fvm_path_destroy(line);
    return result == FVM_OK && hit && normal_edge == 0 && screen_edge == 1 ? 0 : 1;
}

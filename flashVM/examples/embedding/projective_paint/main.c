/* Copyright (c) 2026 bhgv
 * EN: Sample a projected path's local coordinates with an independent C89 program.
 * RU: Получить локальные координаты проекции самостоятельной программой C89.
 */
#include "flashvm/projective_paint.h"
#include <math.h>
#include <stdio.h>

int main(void)
{
    const FVM_Scene3DMatrix world = {{1, 0, 1, 0, 0, 1, 0, 0,
        0, 0, 1, 0, 0, 0, 0, 1}};
    const FVM_Scene3DCamera camera = {0, 0, 100};
    const FVM_Affine host = {1.5, 0, 0, 1.25, 8, 7};
    FVM_ProjectivePaintMap map;
    double x, y;

    /* EN: Prepare a copy, then invert a pixel center.
     * RU: Подготовить копию, затем обратить центр пикселя. */
    if (fvm_projective_paint_map_prepare(&world, &camera, &host, 1e-6, &map) != FVM_OK ||
        fvm_projective_paint_map_sample(&map, 38, 32, &x, &y) != FVM_OK ||
        fabs(x - 25) > 1e-9 || fabs(y - 25) > 1e-9)
    {
        return 1;
    }
    printf("local point %.2f %.2f\n", x, y);

    /* EN: Beyond the horizon no front point is sampled.
     * RU: За горизонтом не выбирается видимая точка. */
    if (fvm_projective_paint_map_sample(&map, 200, 32, &x, &y) != FVM_NOT_FOUND)
    {
        return 1;
    }
    puts("horizon rejected");
    return 0;
}

/* Copyright (c) 2026 bhgv
 * EN: Clip a local tilted rectangle before perspective division.
 * RU: Отсечь локальный наклонный прямоугольник до перспективного деления.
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
    const FVM_PathBounds local = {-1, -2, 4, 2};
    const FVM_PathBounds viewport = {0, -1, 3, 1};
    FVM_Scene3DClippedRect polygon;
    double minimum_x, maximum_x, minimum_y, maximum_y;
    unsigned int i;

    /* EN: Cut at depth 0.5 and viewport edges. There are six vertices.
     * RU: Отсечь по глубине 0.5 и краям viewport. Остаётся шесть вершин. */
    if (fvm_scene3d_clip_rect(&world, &camera, &local, &viewport, 0.5, &polygon) != FVM_OK ||
        polygon.count != 6)
    {
        return 1;
    }
    minimum_x = maximum_x = polygon.vertices[0].stage_x;
    minimum_y = maximum_y = polygon.vertices[0].stage_y;
    for (i = 1; i < polygon.count; ++i)
    {
        const FVM_Scene3DClipVertex *vertex = polygon.vertices + i;
        if (vertex->stage_x < minimum_x)
        {
            minimum_x = vertex->stage_x;
        }
        if (vertex->stage_x > maximum_x)
        {
            maximum_x = vertex->stage_x;
        }
        if (vertex->stage_y < minimum_y)
        {
            minimum_y = vertex->stage_y;
        }
        if (vertex->stage_y > maximum_y)
        {
            maximum_y = vertex->stage_y;
        }
    }
    printf("vertices %u\n", polygon.count);
    printf("stage %.3f %.3f %.3f %.3f\n", minimum_x, minimum_y, maximum_x, maximum_y);
    return fabs(minimum_x - 1.5) <= 1e-8 && fabs(minimum_y + 1) <= 1e-8 &&
        fabs(maximum_x - 3) <= 1e-8 && fabs(maximum_y - 1) <= 1e-8 ? 0 : 1;
}

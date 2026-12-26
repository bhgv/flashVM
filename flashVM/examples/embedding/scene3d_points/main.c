/* Copyright (c) 2026 bhgv
 * [GC:] EN: Project a retained native clip point through its shared camera snapshot.
 * RU: Проецировать точку удерживаемого клипа через общий снимок камеры.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/gc.h"
#include <stdio.h>
#include <math.h>


/* EN: Compare the analytic result using a fixed absolute tolerance.
 * RU: Сравнить аналитический результат с заданным абсолютным допуском. */
static int near(double actual, double expected)
{
    return fabs(actual - expected) < 1e-6;
}


/* [GC:] EN: Keep the clip alive, read caller-owned snapshots and release it.
 * RU: Удержать клип, прочитать копии в память вызывающего и освободить клип. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *clip = 0;
    FVM_Affine affine = {1, 0, 0, 1, 220, 270};
    FVM_Scene3DProjection projection = {90, 100, 150};
    FVM_Scene3DMatrix world;
    FVM_Scene3DCamera camera;
    double x, y, lx, ly;
    int pinned = 0, status = 1;

    if (fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK ||
        fvm_standard_install(context) != FVM_OK ||
        fvm_movieclip_create(context, "panel", 1, &clip) != FVM_OK ||
        fvm_gc_pin(context, clip) != FVM_OK)
    {
        goto cleanup;
    }
    pinned = 1;

    /* EN: Prepare local pose and a camera; without SWF, field 90 gives f=250.
     * RU: Задаём позу и камеру; без SWF угол 90° даёт f=250. */
    if (fvm_movieclip_set_matrix(context, clip, &affine) != FVM_OK ||
        fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_Z, 250) != FVM_OK ||
        fvm_scene3d_clip_set_projection(context, clip, &projection) != FVM_OK ||
        fvm_scene3d_clip_projection_state(context, clip, 1, &world, &camera) != FVM_OK ||
        fvm_scene3d_project(&world, &camera, 40, -20, 0, &x, &y) != FVM_OK ||
        !near(x, 180) || !near(y, 200) ||
        fvm_scene3d_unproject(&world, &camera, x, y, &lx, &ly) != FVM_OK ||
        !near(lx, 40) || !near(ly, -20))
    {
        goto cleanup;
    }
    printf("screen %.0f %.0f\nlocal %.0f %.0f\n", x, y, lx, ly);

    /* EN: Query a deeper point using the same numeric snapshot.
     * RU: Запросить более глубокую точку тем же числовым снимком. */
    if (fvm_scene3d_project(&world, &camera, 0, 0, 250, &x, &y) != FVM_OK ||
        !near(x, 140) || !near(y, 190))
    {
        goto cleanup;
    }
    printf("deeper %.0f %.0f\n", x, y);

    /* EN: Clear the pose; the pure affine case does not require the camera.
     * RU: Убрать позу; для обычного affine камера не нужна. */
    if (fvm_scene3d_clip_set_transform(context, clip, &affine, 0) != FVM_OK ||
        fvm_scene3d_clip_projection_state(context, clip, 1, &world, &camera) != FVM_NOT_FOUND)
    {
        goto cleanup;
    }
    puts("flat gate");
    status = 0;

cleanup:
    if (pinned)
    {
        fvm_gc_unpin(context, clip);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    if (status)
    {
        fputs("scene3d points tutorial failed\n", stderr);
    }
    return status;
}

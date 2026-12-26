/* Copyright (c) 2026 bhgv
 * EN: Query pointer coordinates and the clip's own painted paths.
 * RU: Запросить координаты указателя и собственные контуры клипа.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/gc.h"
#include <stdio.h>
#include <math.h>


/* EN: Use standard drawing methods through the C object API.
 * RU: Использовать стандартные методы рисования через C API объектов. */
static int draw(FVM_Context *context, FVM_Object *clip, const char *name,
                unsigned int count, double x, double y)
{
    FVM_Value args[2], out;
    fvm_value_number(args, x);
    fvm_value_number(args + 1, y);
    return fvm_object_call(context, clip, name, count, args, &out) == FVM_OK;
}


int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *clip = 0;
    const FVM_Affine position = {1, 0, 0, 1, 220, 270};
    const FVM_Scene3DProjection camera = {90, 100, 150};
    int found;
    double x, y;
    int success = 0, pinned = 0;

    /* EN: Prepare the ordinary local shape and a native projection.
     * RU: Подготовить обычную локальную фигуру и нативную проекцию. */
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
    if (fvm_movieclip_set_matrix(context, clip, &position) != FVM_OK ||
        !draw(context, clip, "beginFill", 1, 0x224466, 0) ||
        !draw(context, clip, "moveTo", 2, 0, 0) ||
        !draw(context, clip, "lineTo", 2, 100, 0) ||
        !draw(context, clip, "lineTo", 2, 100, 100) ||
        !draw(context, clip, "lineTo", 2, 0, 100) ||
        !draw(context, clip, "lineTo", 2, 0, 0) ||
        !draw(context, clip, "endFill", 0, 0, 0) ||
        fvm_scene3d_clip_set_projection(context, clip, &camera) != FVM_OK ||
        fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_Z, 250) != FVM_OK ||
        fvm_scene3d_clip_hit_own_shape(context, clip, 180, 230, &found) != FVM_OK ||
        !found ||
        fvm_scene3d_clip_stage_to_local(context, clip, 180, 230, &x, &y) != FVM_OK ||
        fabs(x - 40) > 1e-6 || fabs(y - 40) > 1e-6)
    {
        goto cleanup;
    }
    printf("projected %d %.3f %.3f\n", found, x, y);

    /* EN: Remove the pose and convert the original affine Stage point.
     * RU: Удалить позу и преобразовать исходную affine-точку сцены. */
    if (fvm_scene3d_clip_set_transform(context, clip, 0, 0) != FVM_OK ||
        fvm_scene3d_clip_hit_own_shape(context, clip, 240, 300, &found) != FVM_OK ||
        !found ||
        fvm_scene3d_clip_stage_to_local(context, clip, 240, 300, &x, &y) != FVM_OK ||
        x != 20 || y != 30)
    {
        goto cleanup;
    }
    printf("flat %d %.3f %.3f\n", found, x, y);
    success = 1;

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
    return success ? 0 : 1;
}

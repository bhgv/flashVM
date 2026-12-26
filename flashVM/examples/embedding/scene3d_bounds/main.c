/* Copyright (c) 2026 bhgv
 * EN: Query the Stage bounds of an independently created native clip.
 * RU: Запросить границы сцены самостоятельно созданного нативного клипа.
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
    FVM_PathBounds box;
    int has_geometry;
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
        fvm_scene3d_clip_stage_bounds(context, clip, 1, &box, &has_geometry) != FVM_OK ||
        !has_geometry || fabs(box.x_min - 160) > 1e-6 || fabs(box.y_min - 210) > 1e-6 ||
        fabs(box.x_max - 210) > 1e-6 || fabs(box.y_max - 260) > 1e-6)
    {
        goto cleanup;
    }
    printf("projected %.3f %.3f %.3f %.3f\n", box.x_min, box.y_min, box.x_max, box.y_max);

    /* EN: Remove the pose and read the original affine rectangle.
     * RU: Удалить позу и прочитать исходный affine-прямоугольник. */
    if (fvm_scene3d_clip_set_transform(context, clip, 0, 0) != FVM_OK ||
        fvm_scene3d_clip_stage_bounds(context, clip, 1, &box, &has_geometry) != FVM_OK ||
        !has_geometry || fabs(box.x_min - 220) > 1e-6 || fabs(box.y_min - 270) > 1e-6 ||
        fabs(box.x_max - 320) > 1e-6 || fabs(box.y_max - 370) > 1e-6)
    {
        goto cleanup;
    }
    printf("flat %.3f %.3f %.3f %.3f\n", box.x_min, box.y_min, box.x_max, box.y_max);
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

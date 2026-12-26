/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve an explicitly attached camera along a native clip tree.
 * RU: Найти явно заданную камеру в нативном дереве клипов.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/gc.h"
#include <math.h>
#include <stdio.h>


/* [GC:] EN: Own the runtime and context, pin the parent, borrow its child.
 * RU: Владеть runtime и контекстом, закрепить родителя, заимствовать потомка. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *parent = 0, *child = 0;
    FVM_Value args[2], result;
    FVM_Scene3DProjection parent_camera = {90, 12, 34};
    FVM_Scene3DProjection child_camera = {90, 50, 60};
    FVM_Scene3DProjection found;
    FVM_Scene3DCamera numeric;
    double width, angle;
    int pinned = 0, status = 1;

    if (fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK ||
        fvm_standard_install(context) != FVM_OK ||
        fvm_movieclip_create(context, "parent", 1, &parent) != FVM_OK ||
        fvm_gc_pin(context, parent) != FVM_OK)
    {
        goto cleanup;
    }
    pinned = 1;
    if (fvm_value_string(args, "child") != FVM_OK)
    {
        goto cleanup;
    }
    fvm_value_number(args + 1, 1);
    if (fvm_object_call(context, parent, "createEmptyMovieClip", 2, args, &result) != FVM_OK ||
        result.type != FVM_VALUE_OBJECT)
    {
        goto cleanup;
    }
    child = result.object;

    /* EN: Assign an independent copy. No SWF is loaded, so width is 500.
     * RU: Присваиваем отдельную копию. SWF не загружен, ширина равна 500. */
    if (fvm_scene3d_clip_set_projection(context, parent, &parent_camera) != FVM_OK)
    {
        goto cleanup;
    }
    parent_camera.center_x = -999;
    if (fvm_scene3d_clip_get_projection(context, child, &found, &width) != FVM_NOT_FOUND ||
        fvm_scene3d_clip_resolve_projection(context, child, &found, &width) != FVM_OK ||
        width != 500 || found.center_x != 12 || found.center_y != 34 ||
        fvm_scene3d_projection_to_camera(&found, width, &numeric) != FVM_OK ||
        numeric.focal != 250)
    {
        goto cleanup;
    }
    printf("inherited %.0f %.0f focal %.0f\n", numeric.x, numeric.y, numeric.focal);

    /* EN: Override on the child and compute an angle from focal length.
     * RU: Задаём камеру потомка и вычисляем угол из фокуса. */
    if (fvm_scene3d_projection_from_focal(width, 250, &angle) != FVM_OK ||
        fabs(angle - 90) > 1e-10)
    {
        goto cleanup;
    }
    child_camera.field_of_view = angle;
    if (fvm_scene3d_clip_set_projection(context, child, &child_camera) != FVM_OK ||
        fvm_scene3d_clip_resolve_projection(context, child, &found, &width) != FVM_OK ||
        found.center_x != 50 || found.center_y != 60)
    {
        goto cleanup;
    }
    printf("override %.0f %.0f angle %.0f\n", found.center_x, found.center_y, found.field_of_view);

    /* EN: Clearing the override exposes the parent in the resolution query.
     * RU: Удаление локальной камеры снова открывает камеру родителя в поиске. */
    if (fvm_scene3d_clip_set_projection(context, child, 0) != FVM_OK ||
        fvm_scene3d_clip_resolve_projection(context, child, &found, &width) != FVM_OK ||
        found.center_x != 12 ||
        fvm_scene3d_clip_set_projection(context, parent, 0) != FVM_OK ||
        fvm_scene3d_clip_resolve_projection(context, child, &found, &width) != FVM_NOT_FOUND)
    {
        goto cleanup;
    }
    puts("clear: inherited then absent");
    status = 0;

cleanup:
    /* [GC:] EN: Balance the host pin before destroying its owning context.
     * RU: Снять закрепление хоста до уничтожения владеющего контекста. */
    if (pinned)
    {
        fvm_gc_unpin(context, parent);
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
        fputs("scene3d projection tutorial failed\n", stderr);
    }
    return status;
}

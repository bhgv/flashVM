/* Copyright (c) 2026 bhgv
 * [GC:] EN: Copy a local spatial transform through the public native ABI.
 * RU: Копировать локальное пространственное преобразование через открытый ABI.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/gc.h"
#include <stdio.h>
#include <math.h>


/* [GC:] EN: Keep source and destination alive, copy the pose and color, then
 * return the destination to affine. RU: Удержать источник и цель, скопировать
 * позу и цвет, затем вернуть цель в affine. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *source = 0, *destination = 0;
    FVM_Object *source_matrix = 0, *destination_matrix = 0;
    FVM_Scene3DProjection camera = {90, 77, 88}, read_camera;
    FVM_Affine affine = {1, 0, 0, 1, 10, 20}, flat = {1, 0, 0, 1, 7, 9}, read_affine;
    FVM_Value alpha;
    double z = 0, width = 0, scale = 0;
    int source_pinned = 0, destination_pinned = 0, status = 1;

    if (fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK ||
        fvm_standard_install(context) != FVM_OK ||
        fvm_movieclip_create(context, "source", 1, &source) != FVM_OK ||
        fvm_gc_pin(context, source) != FVM_OK)
    {
        goto cleanup;
    }
    source_pinned = 1;
    if (fvm_movieclip_create(context, "destination", 1, &destination) != FVM_OK ||
        fvm_gc_pin(context, destination) != FVM_OK)
    {
        goto cleanup;
    }
    destination_pinned = 1;

    /* EN: Prepare local pose, alpha and a separate camera on destination.
     * RU: Готовим позу, alpha и самостоятельную камеру назначения. */
    fvm_value_number(&alpha, 37);
    if (fvm_movieclip_set_matrix(context, source, &affine) != FVM_OK ||
        fvm_scene3d_clip_set_translation(context, source, FVM_SCENE3D_AXIS_Z, 80) != FVM_OK ||
        fvm_scene3d_clip_set_scale(context, source, FVM_SCENE3D_AXIS_X, -2) != FVM_OK ||
        fvm_object_set(context, source, "_alpha", &alpha) != FVM_OK ||
        fvm_scene3d_clip_set_projection(context, destination, &camera) != FVM_OK ||
        fvm_scene3d_clip_copy_transform(context, destination, source) != FVM_OK)
    {
        goto cleanup;
    }

    /* EN: Borrow each live Matrix3D while its respective clip retains it.
     * RU: Заимствуем живые Matrix3D, пока их удерживают соответствующие клипы. */
    if (fvm_scene3d_clip_get_matrix3d(context, source, &source_matrix) != FVM_OK ||
        fvm_scene3d_clip_get_matrix3d(context, destination, &destination_matrix) != FVM_OK ||
        source_matrix == destination_matrix ||
        fvm_scene3d_clip_get_translation(context, destination, FVM_SCENE3D_AXIS_Z, &z) != FVM_OK ||
        fvm_scene3d_clip_get_scale(context, destination, FVM_SCENE3D_AXIS_X, &scale) != FVM_OK ||
        fvm_object_get(context, destination, "_alpha", &alpha) != FVM_OK ||
        alpha.type != FVM_VALUE_NUMBER || fabs(alpha.number - 37) > 1e-9 ||
        z != 80 || scale != -2)
    {
        goto cleanup;
    }
    printf("copy z %.0f scale %.0f alpha %.0f\n", z, scale, alpha.number);

    /* EN: Change the origin and ensure the copied target stays independent.
     * RU: Меняем источник и проверяем независимость копии. */
    if (fvm_scene3d_clip_set_translation(context, source, FVM_SCENE3D_AXIS_Z, 160) != FVM_OK ||
        fvm_scene3d_clip_get_translation(context, destination, FVM_SCENE3D_AXIS_Z, &z) != FVM_OK ||
        z != 80 ||
        fvm_scene3d_clip_get_projection(context, destination, &read_camera, &width) != FVM_OK ||
        read_camera.center_x != 77)
    {
        goto cleanup;
    }
    printf("independent z %.0f camera %.0f\n", z, read_camera.center_x);

    /* EN: Clear source spatial pose, copy its ordinary affine; never use the
     * formerly borrowed Matrix3D pointers afterward. RU: Убираем позу источника
     * и копируем обычную affine; прежние заимствованные Matrix3D больше не читаем. */
    if (fvm_scene3d_clip_set_transform(context, source, &flat, 0) != FVM_OK ||
        fvm_scene3d_clip_copy_transform(context, destination, source) != FVM_OK ||
        fvm_scene3d_clip_get_matrix3d(context, destination, &destination_matrix) != FVM_NOT_FOUND ||
        fvm_movieclip_get_matrix(context, destination, &read_affine) != FVM_OK ||
        read_affine.x0 != 7 || read_affine.y0 != 9 ||
        fvm_scene3d_clip_get_translation(context, destination, FVM_SCENE3D_AXIS_Z, &z) != FVM_OK || z != 0)
    {
        goto cleanup;
    }
    printf("flat %.0f %.0f %.0f\n", read_affine.x0, read_affine.y0, z);
    status = 0;

cleanup:
    /* [GC:] EN: Balance all successful pins before context destruction.
     * RU: Снять успешные закрепления до уничтожения контекста. */
    if (destination_pinned)
    {
        fvm_gc_unpin(context, destination);
    }
    if (source_pinned)
    {
        fvm_gc_unpin(context, source);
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
        fputs("scene3d copy tutorial failed\n", stderr);
    }
    return status;
}

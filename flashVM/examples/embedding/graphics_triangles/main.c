/* Copyright (c) 2026 bhgv
 * EN: Copy indexed triangles into retained clips and compare culling.
 * RU: Копировать индексированные треугольники в клипы и сравнить culling.
 */
#include "flashvm/graphics_mesh.h"
#include "flashvm/movieclip.h"
#include "flashvm/scene3d.h"
#include "flashvm/standard.h"
#include "flashvm/gc.h"
#include <stdio.h>


/* EN: Set the ordinary retained fill without ActionScript execution.
 * RU: Установить обычную сохраняемую заливку без исполнения ActionScript. */
static int fill(FVM_Context *context, FVM_Object *clip)
{
    FVM_Value arg, out;
    fvm_value_number(&arg, 0x224466);
    return fvm_object_call(context, clip, "beginFill", 1, &arg, &out) == FVM_OK;
}


/* EN: Query precise geometry using the same API as AS3.
 * RU: Проверить точную геометрию общим с AS3 API. */
static int hit(FVM_Context *context, FVM_Object *clip, double x, double y, int expected)
{
    int found = -1;
    return fvm_scene3d_clip_hit_shape(context, clip, x, y, &found) == FVM_OK && found == expected;
}


int main(void)
{
    double vertices[] = {0, 0, 80, 0, 0, 80, 80, 80};
    long indices[] = {0, 1, 2, 1, 2, 3};
    const long invalid[] = {0, 1, 9};
    const long empty = 0;
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *foreign = 0;
    FVM_Object *both = 0, *culled = 0;
    FVM_GraphicsMesh *mesh = 0;
    int status = 1;

    /* EN: Prepare the numerical mesh independently of the VM.
     * RU: Подготовить численный mesh независимо от VM. */
    if (fvm_graphics_mesh_build(vertices, 8, indices, 6, 0, 0,
            FVM_GRAPHICS_MESH_CULL_NONE, 10, &mesh) != FVM_OK ||
        fvm_graphics_mesh_count(mesh) != 2)
    {
        goto done;
    }

    /* EN: Install ordinary drawing types and pin managed clips.
     * RU: Установить обычные типы рисования и закрепить клипы. */
    if (fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK ||
        fvm_context_create(runtime, &foreign) != FVM_OK ||
        fvm_standard_install(context) != FVM_OK ||
        fvm_movieclip_create(context, "both", 1, &both) != FVM_OK ||
        fvm_gc_pin(context, both) != FVM_OK ||
        fvm_movieclip_create(context, "culled", 2, &culled) != FVM_OK ||
        fvm_gc_pin(context, culled) != FVM_OK ||
        !fill(context, both) || !fill(context, culled) ||
        fvm_graphics_clip_append_mesh(context, both, mesh) != FVM_OK ||
        fvm_graphics_clip_draw_triangles(context, culled, vertices, 8, indices, 6,
            0, 0, FVM_GRAPHICS_MESH_CULL_POSITIVE, 10) != FVM_OK)
    {
        goto done;
    }

    /* EN: Failure and empty input must not publish new triangles.
     * RU: Ошибки и пустой ввод не должны добавлять треугольники. */
    if (fvm_graphics_clip_append_mesh(foreign, culled, mesh) != FVM_INVALID_ARGUMENT ||
        fvm_graphics_clip_draw_triangles(context, culled, vertices, 8, invalid, 3,
            0, 0, FVM_GRAPHICS_MESH_CULL_NONE, 10) != FVM_INVALID_ARGUMENT ||
        fvm_graphics_clip_draw_triangles(context, culled, vertices, 8, &empty, 0,
            0, 0, FVM_GRAPHICS_MESH_CULL_NONE, 10) != FVM_OK ||
        fvm_graphics_clip_draw_triangles(context, culled, vertices, 8, indices, 6,
            0, 0, FVM_GRAPHICS_MESH_CULL_NONE, 9) != FVM_UNSUPPORTED)
    {
        goto done;
    }

    /* EN: Release the native mesh, mutate arrays, and collect garbage.
     * RU: Освободить mesh, изменить массивы и выполнить сборку мусора. */
    fvm_graphics_mesh_destroy(mesh);
    mesh = 0;
    vertices[0] = 1000;
    indices[0] = 3;
    if (fvm_gc_collect(context, 0) != FVM_OK ||
        !hit(context, both, 10, 10, 1) || !hit(context, both, 70, 70, 1) ||
        !hit(context, culled, 10, 10, 0) || !hit(context, culled, 70, 70, 1))
    {
        goto done;
    }
    puts("both 1 1");
    puts("culled 0 1");
    puts("preserved 1");
    status = 0;

done:
    fvm_graphics_mesh_destroy(mesh);
    if (foreign)
    {
        fvm_context_destroy(foreign);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return status;
}

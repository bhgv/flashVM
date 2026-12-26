/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify spatial Transform copies and allocation rollback.
 * RU: Проверить пространственное копирование Transform и откат выделений.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "flashvm/stage.h"
#include "flashvm/exception.h"
#include "flashvm/property.h"
#include "../src/core/runtime.hpp"
#include "../src/standard/transform_scene.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

static long allocation_allowance = -1; /* EN: -1 disables fault injection. / RU: -1 отключает инъекции отказов. */


/* EN: Fail the selected native allocation; all other sites use matching malloc/free.
 * RU: Отказать на выбранном выделении; остальные используют согласованные malloc/free. */
void *operator new(std::size_t size) throw(std::bad_alloc)
{
    if (allocation_allowance == 0)
    {
        throw std::bad_alloc();
    }
    if (allocation_allowance > 0)
    {
        --allocation_allowance;
    }
    void *memory = std::malloc(size ? size : 1);
    if (!memory)
    {
        throw std::bad_alloc();
    }
    return memory;
}


/* EN: Release memory allocated above. / RU: Освободить выделенную выше память. */
void operator delete(void *memory) throw()
{
    std::free(memory);
}


/* EN: Apply the same fault boundary to array allocation. / RU: Та же граница отказа для массива. */
void *operator new[](std::size_t size) throw(std::bad_alloc)
{
    return ::operator new(size);
}


/* EN: Release an array allocation. / RU: Освободить память массива. */
void operator delete[](void *memory) throw()
{
    ::operator delete(memory);
}


/* EN: Provide the nonthrowing allocation variant. / RU: Предоставить вариант без исключения. */
void *operator new(std::size_t size, const std::nothrow_t &) throw()
{
    try
    {
        return ::operator new(size);
    }
    catch (const std::bad_alloc &)
    {
        return 0;
    }
}


/* EN: Matching placement cleanup. / RU: Парная очистка при исключении. */
void operator delete(void *memory, const std::nothrow_t &) throw()
{
    ::operator delete(memory);
}


/* EN: Nonthrowing array allocation. / RU: Выделение массива без исключения. */
void *operator new[](std::size_t size, const std::nothrow_t &) throw()
{
    return ::operator new(size, std::nothrow);
}


/* EN: Matching array cleanup. / RU: Парная очистка массива. */
void operator delete[](void *memory, const std::nothrow_t &) throw()
{
    ::operator delete(memory);
}


namespace
{


/* EN: Identify the failed invariant while preserving cleanup.
 * RU: Определить нарушенный инвариант с сохранением очистки. */
bool verify(bool result, const char *description)
{
    if (!result)
    {
        std::fprintf(stderr, "scene3d copy: %s\n", description);
    }
    return result;
}


/* [GC:] EN: Capture numeric pose, matrix identity and color under a live clip.
 * RU: Скопировать числовую позу, идентичность матрицы и цвет живого клипа. */
struct Snapshot
{
    FVM_Scene3DMatrix pose;
    FVM_Scene3DProjection camera;
    FVM_Affine affine;
    FVM_Object *matrix;
    double width, color[8];
    double scale, rotation;

    bool read(FVM_Context *context, FVM_Object *clip)
    {
        return fvm_scene3d_clip_get_pose(context, clip, &pose) == FVM_OK &&
            fvm_scene3d_clip_get_matrix3d(context, clip, &matrix) == FVM_OK &&
            fvm_scene3d_clip_get_projection(context, clip, &camera, &width) == FVM_OK &&
            fvm_movieclip_get_matrix(context, clip, &affine) == FVM_OK &&
            fvm_transform_scene_color(context, clip, false, color) == FVM_OK &&
            fvm_scene3d_clip_get_scale(context, clip, FVM_SCENE3D_AXIS_X, &scale) == FVM_OK &&
            fvm_scene3d_clip_get_rotation(context, clip, FVM_SCENE3D_AXIS_Y, &rotation) == FVM_OK;
    }

    bool same_transform(const Snapshot &other) const
    {
        return std::memcmp(pose.values, other.pose.values, sizeof(pose.values)) == 0 &&
            std::memcmp(color, other.color, sizeof(color)) == 0 &&
            affine.xx == other.affine.xx && affine.xy == other.affine.xy &&
            affine.yx == other.affine.yx && affine.yy == other.affine.yy &&
            affine.x0 == other.affine.x0 && affine.y0 == other.affine.y0 &&
            scale == other.scale && rotation == other.rotation;
    }

    bool same_camera(const Snapshot &other) const
    {
        return width == other.width && camera.field_of_view == other.camera.field_of_view &&
            camera.center_x == other.camera.center_x && camera.center_y == other.camera.center_y;
    }
};


/* [GC:] EN: Every allocation boundary must preserve both snapshots and the
 * reciprocal old Matrix3D edge until commit. RU: Каждый отказ выделения
 * сохраняет обе копии и встречную ссылку Matrix3D до публикации. */
bool sweep(FVM_Context *context, FVM_Object *source, FVM_Object *destination,
           const Snapshot &before, const Snapshot &expected)
{
    for (long attempt = 0; attempt < 1024; ++attempt)
    {
        int redraw = -1;
        if (fvm_stage_take_update(context, &redraw) != FVM_OK)
        {
            return false;
        }
        allocation_allowance = attempt;
        const FVM_Result status = fvm_scene3d_clip_copy_transform(context, destination, source);
        allocation_allowance = -1;
        Snapshot actual, origin;
        if (!verify(actual.read(context, destination) && origin.read(context, source) &&
            origin.same_transform(expected) && origin.same_camera(expected) && origin.matrix == expected.matrix &&
            actual.same_camera(before), "source and destination camera survive"))
        {
            return false;
        }
        if (status == FVM_OK)
        {
            return verify(attempt > 0 && actual.same_transform(expected) &&
                actual.matrix != expected.matrix && actual.matrix != before.matrix &&
                before.matrix->resource_result_valid == false &&
                actual.matrix->resource_result_valid && actual.matrix->resource_result.object == destination &&
                fvm_stage_get_update(context, &redraw) == FVM_OK && redraw,
                "independent copied pose and color, redraw and detached old owner");
        }
        if (!verify(status == FVM_OUT_OF_MEMORY && actual.same_transform(before) &&
            actual.matrix == before.matrix && before.matrix->resource_result_valid &&
            before.matrix->resource_result.object == destination &&
            fvm_stage_get_update(context, &redraw) == FVM_OK && !redraw &&
            fvm_gc_collect(context, 0) == FVM_OK, "allocation rollback and GC"))
        {
            return false;
        }
    }
    return verify(false, "allocation sweep must reach success");
}


/* EN: Compare the old affine decomposition with a tight numeric tolerance.
 * RU: Сравнить прежнюю декомпозицию affine с малым числовым допуском. */
bool affine_near(const FVM_Affine &a, const FVM_Affine &b)
{
    return std::fabs(a.xx - b.xx) < 1e-10 && std::fabs(a.xy - b.xy) < 1e-10 &&
        std::fabs(a.yx - b.yx) < 1e-10 && std::fabs(a.yy - b.yy) < 1e-10 &&
        std::fabs(a.x0 - b.x0) < 1e-10 && std::fabs(a.y0 - b.y0) < 1e-10;
}


/* [GC:] EN: Verify failure-atomic removal of a live pose for a flat source.
 * RU: Проверить атомарное удаление живой позы при копировании 2D-источника. */
bool sweep_flat(FVM_Context *context, FVM_Object *source, FVM_Object *destination,
                const Snapshot &before, const FVM_Affine &expected)
{
    for (long attempt = 0; attempt < 1024; ++attempt)
    {
        int redraw = -1;
        if (fvm_stage_take_update(context, &redraw) != FVM_OK)
        {
            return false;
        }
        allocation_allowance = attempt;
        const FVM_Result status = fvm_scene3d_clip_copy_transform(context, destination, source);
        allocation_allowance = -1;
        if (status == FVM_OK)
        {
            FVM_Affine affine;
            FVM_Scene3DProjection camera;
            FVM_Object *matrix = 0;
            double width = 0;
            return verify(attempt > 0 &&
                fvm_movieclip_get_matrix(context, destination, &affine) == FVM_OK &&
                affine_near(affine, expected) &&
                fvm_scene3d_clip_get_matrix3d(context, destination, &matrix) == FVM_NOT_FOUND &&
                !before.matrix->resource_result_valid &&
                fvm_scene3d_clip_get_projection(context, destination, &camera, &width) == FVM_OK &&
                camera.field_of_view == before.camera.field_of_view &&
                camera.center_x == before.camera.center_x && camera.center_y == before.camera.center_y &&
                width == before.width && fvm_stage_get_update(context, &redraw) == FVM_OK && redraw,
                "flat copy detaches pose, preserves camera and requests redraw");
        }
        Snapshot actual;
        if (!verify(status == FVM_OUT_OF_MEMORY && actual.read(context, destination) &&
            actual.same_transform(before) && actual.same_camera(before) && actual.matrix == before.matrix &&
            before.matrix->resource_result_valid && before.matrix->resource_result.object == destination &&
            fvm_stage_get_update(context, &redraw) == FVM_OK && !redraw && fvm_gc_collect(context, 0) == FVM_OK,
            "flat copy allocation rollback"))
        {
            return false;
        }
    }
    return verify(false, "flat allocation sweep must reach success");
}


/* [GC:] EN: A failing source getter explicitly changes destination Y. That
 * guest side effect must remain, while copy publication must not begin.
 * RU: Геттер источника перед отказом явно меняет Y цели. Этот побочный
 * эффект должен сохраниться, а публикация копии не должна начаться. */
FVM_Result fail_source_get(FVM_Context *context, FVM_Object *, unsigned int,
                           const FVM_Value *, FVM_Value *out, void *raw)
{
    FVM_Value value;
    fvm_value_number(&value, 31);
    const FVM_Result status = fvm_object_set(context, static_cast<FVM_Object *>(raw), "_y", &value);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_value_number(out, 77);
    return fvm_exception_raise(context, out);
}


/* [GC:] EN: Check both 3D-to-3D and 2D-to-3D assignments with retained live
 * identities. RU: Проверить присваивания 3D->3D и 2D->3D с удерживаемыми
 * живыми объектами. */
bool exercise(FVM_Context *context, FVM_Context *foreign)
{
    FVM_Object *source = 0, *destination = 0;
    const FVM_Affine initial = {1, 0, 0, 1, 5, 6};
    const FVM_Affine flat = {2, 1, 3, 4, 10, 20};
    const FVM_Scene3DProjection source_camera = {90, 12, 34};
    const FVM_Scene3DProjection dest_camera = {75, 50, 60};
    const double source_color[8] = {0.5, 1, 2, 0.75, 4, 5, 6, 7};
    const double dest_color[8] = {1, 1, 1, 1, 0, 0, 0, 0};
    if (!verify(fvm_standard_install(context) == FVM_OK &&
        fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_movieclip_create(context, "source", 1, &source) == FVM_OK &&
        fvm_gc_pin(context, source) == FVM_OK &&
        fvm_movieclip_create(context, "destination", 1, &destination) == FVM_OK &&
        fvm_gc_pin(context, destination) == FVM_OK &&
        fvm_movieclip_set_matrix(context, source, &initial) == FVM_OK &&
        fvm_scene3d_clip_set_translation(context, source, FVM_SCENE3D_AXIS_Z, 75) == FVM_OK &&
        fvm_scene3d_clip_set_scale(context, source, FVM_SCENE3D_AXIS_X, -2) == FVM_OK &&
        fvm_scene3d_clip_set_rotation(context, source, FVM_SCENE3D_AXIS_Y, 90) == FVM_OK &&
        fvm_scene3d_clip_set_translation(context, destination, FVM_SCENE3D_AXIS_Z, 99) == FVM_OK &&
        fvm_scene3d_clip_set_projection(context, source, &source_camera) == FVM_OK &&
        fvm_scene3d_clip_set_projection(context, destination, &dest_camera) == FVM_OK &&
        fvm_transform_scene_set_color(context, source, source_color) == FVM_OK &&
        fvm_transform_scene_set_color(context, destination, dest_color) == FVM_OK, "native fixtures"))
    {
        return false;
    }
    Snapshot before, expected, after;
    if (!verify(before.read(context, destination) && expected.read(context, source) &&
        fvm_gc_pin(context, before.matrix) == FVM_OK &&
        fvm_scene3d_clip_copy_transform(foreign, destination, source) == FVM_INVALID_ARGUMENT,
        "snapshots and foreign context isolation") ||
        !sweep(context, source, destination, before, expected))
    {
        return false;
    }
    if (!verify(after.read(context, destination) &&
        fvm_gc_pin(context, after.matrix) == FVM_OK &&
        fvm_scene3d_clip_copy_transform(context, destination, destination) == FVM_OK,
        "self copy retains live object"))
    {
        return false;
    }
    FVM_Object *again = 0;
    double depth = 0;
    if (!verify(fvm_scene3d_clip_get_matrix3d(context, destination, &again) == FVM_OK &&
        again == after.matrix &&
        fvm_scene3d_clip_set_translation(context, source, FVM_SCENE3D_AXIS_Z, 150) == FVM_OK &&
        fvm_scene3d_clip_get_translation(context, destination, FVM_SCENE3D_AXIS_Z, &depth) == FVM_OK &&
        depth == 75 &&
        fvm_scene3d_clip_set_transform(context, source, &flat, 0) == FVM_OK, "independent mutation") ||
        !sweep_flat(context, source, destination, after, flat))
    {
        return false;
    }
    FVM_Affine actual;
    FVM_Scene3DProjection camera;
    double width = 0;
    int deleted = 0;
    FVM_GCRootFrame *roots = context->gc_frames;
    FVM_Affine changed = flat;
    changed.y0 = 31;
    if (!verify(fvm_object_delete(context, source, "_x", &deleted) == FVM_OK && deleted &&
        fvm_object_define_accessor_rooted(context, source, "_x", fail_source_get, 0,
                                         destination, destination) == FVM_OK &&
        fvm_scene3d_clip_copy_transform(context, destination, source) == FVM_EXCEPTION &&
        fvm_exception_clear(context) == FVM_OK &&
        fvm_movieclip_get_matrix(context, destination, &actual) == FVM_OK &&
        affine_near(actual, changed) &&
        fvm_scene3d_clip_get_projection(context, destination, &camera, &width) == FVM_OK &&
        camera.center_x == dest_camera.center_x &&
        context->gc_frames == roots && !context->gc_native_depth,
        "getter exception preserves explicit side effect and restores root frames"))
    {
        return false;
    }
    return fvm_gc_unpin(context, before.matrix) == FVM_OK &&
        fvm_gc_unpin(context, after.matrix) == FVM_OK &&
        fvm_gc_unpin(context, source) == FVM_OK && fvm_gc_unpin(context, destination) == FVM_OK;
}
}


/* [GC:] EN: Release both contexts after tests.
 * RU: Освободить оба контекста после тестов. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *foreign = 0;
    bool ok = fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_context_create(runtime, &foreign) == FVM_OK;
    if (ok)
    {
        ok = exercise(context, foreign);
    }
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
    if (ok)
    {
        std::puts("PASS whole Transform copy, independent pose/color, camera, GC and allocation rollback");
    }
    return ok ? 0 : 1;
}

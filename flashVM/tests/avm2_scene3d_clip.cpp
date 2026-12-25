/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify live clip spatial snapshots, native hierarchy, viewport offsets,
 * transactional failure and collection without changing the existing affine path.
 * RU: Проверить пространственные копии живых клипов, нативное дерево, смещения
 * области показа, отказ без записи и GC без изменения прежнего пути 2D.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "../src/core/runtime.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/standard/movieclip_viewport.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <cstdlib>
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


/* EN: Report the failed contract and preserve ordinary cleanup.
 * RU: Сообщить о нарушенном контракте и сохранить обычную очистку. */
bool check(bool condition, const char *description)
{
    if (!condition)
    {
        std::fprintf(stderr, "scene3d clip: %s\n", description);
    }
    return condition;
}


/* [GC:] EN: Create one real native child retained by its parent.
 * RU: Создать нативного потомка, удерживаемого родителем. */
FVM_Object *child(FVM_Context *context, FVM_Object *parent, const char *name)
{
    FVM_Value args[2], out;
    if (fvm_value_string(args, name) != FVM_OK)
    {
        return 0;
    }
    fvm_value_number(args + 1, 1);
    return fvm_object_call(context, parent, "createEmptyMovieClip", 2, args, &out) == FVM_OK &&
        out.type == FVM_VALUE_OBJECT ? out.object : 0;
}


/* EN: Test the three translation coordinates of a spatial matrix.
 * RU: Проверить три компоненты переноса пространственной матрицы. */
bool position(const FVM_Scene3DMatrix &matrix, double x, double y, double z)
{
    return std::fabs(matrix.values[12] - x) < 1e-5 &&
        std::fabs(matrix.values[13] - y) < 1e-5 &&
        std::fabs(matrix.values[14] - z) < 1e-5;
}


/* [GC:] EN: Prepare the same stored viewport record consumed by the 2D renderer.
 * RU: Подготовить ту же сохранённую область показа, которую читает вывод 2D. */
bool viewport(FVM_Context *context, FVM_Object *clip)
{
    FVM_Object *data = 0, *rect = 0;
    if (fvm_movieclip_storage::state(clip, data) != FVM_OK ||
        fvm_object_create(context, &rect) != FVM_OK ||
        fvm_gc_pin(context, rect) != FVM_OK)
    {
        return false;
    }
    rect->properties["x"] = fvm_movieclip_storage::number(1);
    rect->properties["y"] = fvm_movieclip_storage::number(2);
    rect->properties["width"] = fvm_movieclip_storage::number(100);
    rect->properties["height"] = fvm_movieclip_storage::number(80);
    data->properties[fvm_movieclip_viewport::Scroll] = fvm_movieclip_storage::object(rect);
    return fvm_gc_unpin(context, rect) == FVM_OK;
}


/* [GC:] EN: Sweep allocation boundaries until the first successful publication.
 * Verify absence or the preceding snapshot on every injected failure.
 * RU: Перебрать границы выделения до первой успешной публикации. При каждом
 * отказе проверить отсутствие позы либо прежнюю копию. */
bool publish_with_failures(FVM_Context *context, FVM_Object *clip, const FVM_Scene3DMatrix &pose,
                           const FVM_Scene3DMatrix *previous)
{
    const long max_attempts = 128; /* EN: Bound the fault sweep. / RU: Ограничить перебор отказов. */
    for (long attempt = 0; attempt < max_attempts; ++attempt)
    {
        allocation_allowance = attempt;
        const FVM_Result result = fvm_scene3d_clip_set_pose(context, clip, &pose);
        allocation_allowance = -1;
        FVM_Scene3DMatrix readback;
        const FVM_Result read = fvm_scene3d_clip_get_pose(context, clip, &readback);
        if (result == FVM_OK)
        {
            return check(attempt > 0 && read == FVM_OK &&
                std::memcmp(&readback, &pose, sizeof(pose)) == 0, "allocation sweep success");
        }
        if (!check(result == FVM_OUT_OF_MEMORY &&
            (previous ? read == FVM_OK && std::memcmp(&readback, previous, sizeof(readback)) == 0 :
                read == FVM_NOT_FOUND) && fvm_gc_collect(context, 0) == FVM_OK, "allocation rollback"))
        {
            return false;
        }
    }
    return check(false, "allocation sweep exceeded bound");
}


/* EN: Compare the six affine coordinates without relying on pointer identity.
 * RU: Сравнить шесть аффинных координат независимо от указателей. */
bool equal_affine(const FVM_Affine &a, const FVM_Affine &b)
{
    const double av[] = {a.xx, a.yx, a.xy, a.yy, a.x0, a.y0};
    const double bv[] = {b.xx, b.yx, b.xy, b.yy, b.x0, b.y0};
    for (size_t i = 0; i < sizeof(av) / sizeof(av[0]); ++i)
    {
        if (std::fabs(av[i] - bv[i]) > 1e-6)
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Sweep all allocation boundaries of one combined transition. Verify
 * old affine and spatial snapshots after every failure; both change on success.
 * RU: Перебрать все границы выделения объединённого перехода. После каждого
 * отказа проверить обе прежние матрицы; при успехе обе меняются. */
bool transition(FVM_Context *context, FVM_Object *clip, const FVM_Affine *affine,
                const FVM_Scene3DMatrix *matrix, const FVM_Affine &expected)
{
    FVM_Scene3DMatrix old_pose;
    const FVM_Result before_pose = fvm_scene3d_clip_get_pose(context, clip, &old_pose);
    FVM_Affine before;
    if (!check((before_pose == FVM_NOT_FOUND || before_pose == FVM_OK) &&
        fvm_movieclip_get_matrix(context, clip, &before) == FVM_OK, "transition before"))
    {
        return false;
    }
    const long max_attempts = 1024; /* EN: Bound the map-copy fault sweep. / RU: Ограничить перебор отказов копирования таблиц. */
    for (long attempt = 0; attempt < max_attempts; ++attempt)
    {
        allocation_allowance = attempt;
        const FVM_Result result = fvm_scene3d_clip_set_transform(context, clip, affine, matrix);
        allocation_allowance = -1;
        FVM_Affine current;
        FVM_Scene3DMatrix current_pose;
        const FVM_Result read_pose = fvm_scene3d_clip_get_pose(context, clip, &current_pose);
        if (!check(fvm_movieclip_get_matrix(context, clip, &current) == FVM_OK, "transition readback"))
        {
            return false;
        }
        if (result == FVM_OK)
        {
            return check(attempt > 0 && equal_affine(current, expected) &&
                (matrix ? read_pose == FVM_OK && std::memcmp(&current_pose, matrix, sizeof(current_pose)) == 0 :
                          read_pose == FVM_NOT_FOUND), "transition success");
        }
        if (!check(result == FVM_OUT_OF_MEMORY && equal_affine(current, before) && read_pose == before_pose &&
            (before_pose != FVM_OK || std::memcmp(&current_pose, &old_pose, sizeof(current_pose)) == 0) &&
            fvm_gc_collect(context, 0) == FVM_OK, "combined transition rollback"))
        {
            return false;
        }
    }
    return check(false, "combined transition sweep exceeded bound");
}


/* [GC:] EN: Run the numeric and GC checks in context; foreign is another live context.
 * RU: Выполнить числовые проверки и GC в context; foreign — другой живой контекст. */
bool exercise(FVM_Context *context, FVM_Context *foreign)
{
    FVM_Object *root = 0;
    const FVM_Affine root2d = {1, 0, 0, 1, 10, 20};
    const FVM_Affine middle2d = {1, 0, 0, 1, 2, 3};
    const FVM_Affine leaf2d = {1, 0, 0, 1, 5, 7};
    if (!check(fvm_standard_install(context) == FVM_OK &&
        fvm_movieclip_create(context, "root", 1, &root) == FVM_OK &&
        fvm_gc_pin(context, root) == FVM_OK, "root"))
    {
        return false;
    }
    FVM_Object *middle = child(context, root, "middle");
    FVM_Object *leaf = middle ? child(context, middle, "leaf") : 0;
    if (!check(middle && leaf && fvm_gc_pin(context, leaf) == FVM_OK &&
        fvm_movieclip_set_matrix(context, root, &root2d) == FVM_OK &&
        fvm_movieclip_set_matrix(context, middle, &middle2d) == FVM_OK &&
        fvm_movieclip_set_matrix(context, leaf, &leaf2d) == FVM_OK, "native hierarchy"))
    {
        return false;
    }
    FVM_Scene3DMatrix world, pose, saved, copy;
    int has_pose = -1;
    if (!check(fvm_scene3d_clip_world_pose(context, leaf, &world, &has_pose) == FVM_OK &&
        has_pose == 0 && position(world, 17, 30, 0) &&
        fvm_scene3d_from_affine(&middle2d, &pose) == FVM_OK, "pure 2D ancestry"))
    {
        return false;
    }
    saved = world;
    if (!check(fvm_scene3d_clip_get_pose(context, middle, &world) == FVM_NOT_FOUND &&
        std::memcmp(&saved, &world, sizeof(saved)) == 0, "missing pose"))
    {
        return false;
    }
    pose.values[0] = 0.6f;
    pose.values[2] = -0.8f;
    pose.values[8] = 0.8f;
    pose.values[10] = 0.6f;
    pose.values[14] = 100;
    saved = pose;
    if (!publish_with_failures(context, middle, pose, 0))
    {
        return false;
    }
    pose.values[14] = 300;
    if (!check(fvm_scene3d_clip_get_pose(context, middle, &copy) == FVM_OK &&
        std::memcmp(&saved, &copy, sizeof(saved)) == 0, "snapshot ownership"))
    {
        return false;
    }
    if (!publish_with_failures(context, middle, pose, &saved) ||
        !check(fvm_scene3d_clip_set_pose(context, middle, &saved) == FVM_OK, "restore pose"))
    {
        return false;
    }
    copy.values[14] = 400;
    FVM_Affine unchanged;
    if (!check(fvm_movieclip_get_matrix(context, middle, &unchanged) == FVM_OK &&
        unchanged.x0 == 2 && unchanged.y0 == 3 && unchanged.xx == 1 &&
        fvm_scene3d_clip_world_pose(context, leaf, &world, &has_pose) == FVM_OK &&
        has_pose == 1 && position(world, 15, 30, 96), "mixed hierarchy and unchanged affine"))
    {
        return false;
    }
    if (!check(viewport(context, middle) &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_scene3d_clip_world_pose(context, leaf, &world, &has_pose) == FVM_OK &&
        has_pose == 1 && position(world, 14.4, 28, 96.8), "viewport offset and traced GC"))
    {
        return false;
    }
    const FVM_Scene3DCamera camera = {100, 50, 100};
    double x, y, lx, ly;
    if (!check(fvm_scene3d_project(&world, &camera, 2.5, 3.75, 0, &x, &y) == FVM_OK &&
        fvm_scene3d_unproject(&world, &camera, x, y, &lx, &ly) == FVM_OK &&
        std::fabs(lx - 2.5) < 1e-7 && std::fabs(ly - 3.75) < 1e-7, "live inverse plane"))
    {
        return false;
    }
    FVM_Scene3DMatrix relative;
    int relative_spatial = -1;
    if (!check(fvm_scene3d_clip_relative_pose(context, leaf, middle, &relative, &relative_spatial) == FVM_OK &&
        relative_spatial == 1 && position(relative, 5, 7, 0), "relative live child coordinates"))
    {
        return false;
    }
    const FVM_Scene3DMatrix saved_relative = relative;
    if (!check(fvm_scene3d_clip_relative_pose(foreign, leaf, middle, &relative, &relative_spatial) == FVM_INVALID_ARGUMENT &&
        std::memcmp(&relative, &saved_relative, sizeof(relative)) == 0 && relative_spatial == 1, "relative foreign rollback"))
    {
        return false;
    }
    copy = world;
    pose.values[0] = std::numeric_limits<float>::infinity();
    if (!check(fvm_scene3d_clip_set_pose(context, middle, &pose) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_get_pose(context, middle, &pose) == FVM_OK &&
        std::memcmp(&saved, &pose, sizeof(saved)) == 0 &&
        fvm_scene3d_clip_world_pose(foreign, leaf, &world, &has_pose) == FVM_INVALID_ARGUMENT &&
        std::memcmp(&copy, &world, sizeof(copy)) == 0 && has_pose == 1, "invalid and foreign input"))
    {
        return false;
    }
    FVM_Object *data = 0;
    if (!check(fvm_movieclip_storage::state(root, data) == FVM_OK, "root state"))
    {
        return false;
    }
    const FVM_Value previous = data->properties["parent"];
    data->properties["parent"] = fvm_movieclip_storage::object(root);
    const FVM_Result cyclic = fvm_scene3d_clip_world_pose(context, leaf, &world, &has_pose);
    data->properties["parent"] = fvm_movieclip_storage::number(1);
    const FVM_Result malformed = fvm_scene3d_clip_world_pose(context, leaf, &world, &has_pose);
    data->properties["parent"] = previous;
    if (!check(malformed == FVM_INVALID_ARGUMENT && cyclic == FVM_INVALID_ARGUMENT && std::memcmp(&copy, &world, sizeof(copy)) == 0 &&
        has_pose == 1, "bounded cycle and unchanged outputs"))
    {
        return false;
    }
    if (!check(fvm_scene3d_clip_set_pose(context, middle, 0) == FVM_OK &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_scene3d_clip_world_pose(context, leaf, &world, &has_pose) == FVM_OK &&
        has_pose == 0 && position(world, 16, 28, 0), "clear and affine viewport"))
    {
        return false;
    }
    const FVM_Affine flat = {2, 0, 0, -3, 50, 60};
    FVM_Scene3DMatrix full;
    if (!check(fvm_scene3d_from_affine(&flat, &full) == FVM_OK, "transition seed"))
    {
        return false;
    }
    full.values[14] = 100;
    if (!transition(context, leaf, 0, &full, flat))
    {
        return false;
    }
    const FVM_Affine second = {1, 0, 0, 0, 80, 90};
    if (!check(fvm_scene3d_from_affine(&second, &full) == FVM_OK, "singular seed"))
    {
        return false;
    }
    full.values[14] = 70;
    if (!transition(context, leaf, 0, &full, second) ||
        !check(fvm_scene3d_clip_relative_pose(context, root, leaf, &relative, &relative_spatial) == FVM_INVALID_ARGUMENT &&
            std::memcmp(&relative, &saved_relative, sizeof(relative)) == 0 && relative_spatial == 1, "singular target rollback") ||
        !check(fvm_scene3d_clip_set_transform(context, leaf, &leaf2d, &full) == FVM_INVALID_ARGUMENT &&
            fvm_scene3d_clip_get_pose(context, leaf, &relative) == FVM_OK &&
            std::memcmp(&relative, &full, sizeof(relative)) == 0 &&
            fvm_movieclip_get_matrix(context, leaf, &unchanged) == FVM_OK &&
            equal_affine(unchanged, second), "ambiguous transition rejected") ||
        !check(fvm_scene3d_clip_set_transform(context, leaf, 0, 0) == FVM_OK &&
            fvm_scene3d_clip_get_pose(context, leaf, &relative) == FVM_NOT_FOUND &&
            fvm_movieclip_get_matrix(context, leaf, &unchanged) == FVM_OK &&
            equal_affine(unchanged, second), "clear preserves current XY") ||
        !transition(context, leaf, 0, &full, second) ||
        !transition(context, leaf, &leaf2d, 0, leaf2d))
    {
        return false;
    }
    FVM_Value removed;
    if (!check(fvm_object_call(context, leaf, "removeMovieClip", 0, 0, &removed) == FVM_OK &&
        fvm_scene3d_clip_world_pose(context, leaf, &world, &has_pose) == FVM_OK &&
        has_pose == 0 && position(world, 5, 7, 0), "detached clip"))
    {
        return false;
    }
    return fvm_gc_unpin(context, leaf) == FVM_OK && fvm_gc_unpin(context, root) == FVM_OK;
}
}


/* [GC:] EN: Create two contexts, run the real graph tests, and destroy both.
 * RU: Создать два контекста, проверить реальное дерево и уничтожить оба. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *foreign = 0;
    bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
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
        std::puts("PASS live scene3d clip poses, relative matrices, atomic affine transitions, viewport, allocation rollback and GC");
    }
    return ok ? 0 : 1;
}

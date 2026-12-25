/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify live Matrix3D ownership, failures and reciprocal managed edges.
 * RU: Проверить владение живой Matrix3D, отказы и взаимные управляемые ссылки.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "../src/core/runtime.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/stage.h"
#include "../src/avm2/matrix3d.hpp"
#include "../src/gc/common/weak_object.hpp"
#include "avm2_gc_probe.hpp"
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
using namespace avm2_test;


/* EN: Identify a failed contract without aborting context cleanup.
 * RU: Указать нарушенный контракт, не прерывая очистку контекста. */
bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "scene3d attachment: %s\n", description);
    }
    return good;
}


/* [GC:] EN: Create and pin an independent native object before further allocations.
 * RU: Создать и удержать отдельный нативный объект до дальнейших выделений. */
FVM_Object *matrix(FVM_Context *context, const FVM_Scene3DMatrix &pose)
{
    fvm_avm2::Matrix3DData data;
    std::memcpy(data.values, pose.values, sizeof(data.values));
    FVM_Value value;
    if (fvm_avm2::new_matrix3d_value(context, data, value) != FVM_OK ||
        fvm_gc_pin(context, value.object) != FVM_OK)
    {
        return 0;
    }
    return value.object;
}


/* [GC:] EN: Create a clip unassociated with a movie and retain it explicitly.
 * RU: Создать клип без связи с фильмом и явно удержать его. */
FVM_Object *clip(FVM_Context *context, const char *name)
{
    FVM_Object *object = 0;
    return fvm_movieclip_create(context, name, 1, &object) == FVM_OK &&
        fvm_gc_pin(context, object) == FVM_OK ? object : 0;
}


/* EN: Compare independent numeric pose and affine snapshots to the expected state.
 * RU: Сверить независимые числовые копии позы и affine с ожидаемым состоянием. */
bool attached(FVM_Context *context, FVM_Object *owner, FVM_Object *expected,
              const FVM_Scene3DMatrix &pose, double x, double y)
{
    FVM_Object *value = 0;
    FVM_Scene3DMatrix copy;
    FVM_Affine affine;
    return fvm_scene3d_clip_get_matrix3d(context, owner, &value) == FVM_OK &&
        value == expected && value->resource_result_valid && value->resource_result.object == owner &&
        fvm_scene3d_clip_get_pose(context, owner, &copy) == FVM_OK &&
        std::memcmp(&copy, &pose, sizeof(copy)) == 0 &&
        fvm_movieclip_get_matrix(context, owner, &affine) == FVM_OK &&
        affine.x0 == x && affine.y0 == y;
}


/* [GC:] EN: Inject failure at every allocation of replacement, mutation and
 * clear; inspect every reciprocal edge before allowing a collection.
 * RU: Внести отказ на каждом выделении при замене, правке и очистке; проверить
 * каждую обратную ссылку перед разрешением сборки. */
bool sweep(FVM_Context *context, FVM_Object *owner, FVM_Object *old, FVM_Object *next,
           const FVM_Scene3DMatrix &previous, const FVM_Scene3DMatrix &replacement,
           unsigned int operation)
{
    const FVM_Affine flat = {1, 0, 0, 1, 7, 8};
    for (long attempt = 0; attempt < 128; ++attempt)
    {
        int requested = -1;
        if (fvm_stage_take_update(context, &requested) != FVM_OK)
        {
            return false;
        }
        allocation_allowance = attempt;
        FVM_Result status = FVM_ERROR;
        if (operation == 0)
        {
            status = fvm_scene3d_clip_bind_matrix3d(context, owner, next);
        }
        else if (operation == 1)
        {
            status = fvm_scene3d_matrix3d_set(context, old, &replacement);
        }
        else
        {
            status = fvm_scene3d_clip_set_transform(context, owner, &flat, 0);
        }
        allocation_allowance = -1;
        if (status == FVM_OK)
        {
            return check(attempt > 0, "observed at least one failure boundary");
        }
        if (!check(status == FVM_OUT_OF_MEMORY &&
            attached(context, owner, old, previous, previous.values[12], previous.values[13]) &&
            (!next || !next->resource_result_valid) &&
            fvm_stage_get_update(context, &requested) == FVM_OK && !requested &&
            fvm_gc_collect(context, 0) == FVM_OK, "failure preserves pose, affine, owners and redraw"))
        {
            return false;
        }
    }
    return check(false, "allocation sweep exceeded bound");
}


/* [GC:] EN: Test the independent C ABI under a suspended automatic collector.
 * RU: Проверить независимый C ABI при приостановленной автосборке. */
bool transactions(FVM_Context *context, FVM_Context *foreign)
{
    const FVM_Affine initial = {1, 0, 0, 1, 10, 20};
    const FVM_Affine moved = {1, 0, 0, 1, 50, 60};
    FVM_Scene3DMatrix a, b;
    if (!check(fvm_standard_install(context) == FVM_OK &&
        fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_scene3d_from_affine(&initial, &a) == FVM_OK &&
        fvm_scene3d_from_affine(&moved, &b) == FVM_OK, "initialize"))
    {
        return false;
    }
    a.values[14] = 30;
    b.values[14] = 70;
    FVM_Object *owner = clip(context, "owner");
    FVM_Object *other = clip(context, "other");
    FVM_Object *first = matrix(context, a);
    FVM_Object *second = matrix(context, b);
    FVM_Object *lazy = 0;
    if (!check(owner && other && first && second, "create pinned operands") ||
        !check(fvm_scene3d_clip_set_pose(context, owner, &a) == FVM_OK &&
            fvm_scene3d_clip_get_matrix3d(context, owner, &lazy) == FVM_OK && lazy != first &&
            attached(context, owner, lazy, a, 0, 0), "lazy attachment does not change affine") ||
        !check(fvm_scene3d_clip_bind_matrix3d(context, owner, first) == FVM_OK &&
            !lazy->resource_result_valid && attached(context, owner, first, a, 10, 20) &&
            fvm_scene3d_clip_bind_matrix3d(context, owner, first) == FVM_OK &&
            fvm_scene3d_clip_bind_matrix3d(context, other, first) == FVM_ERROR, "unique owner and rebinding"))
    {
        return false;
    }
    FVM_Object *out = first;
    FVM_Scene3DMatrix invalid = b;
    invalid.values[14] = std::numeric_limits<float>::infinity();
    if (!check(fvm_scene3d_clip_get_matrix3d(context, other, &out) == FVM_NOT_FOUND && out == first &&
        fvm_scene3d_clip_get_matrix3d(foreign, owner, &out) == FVM_INVALID_ARGUMENT && out == first &&
        fvm_scene3d_clip_bind_matrix3d(foreign, owner, first) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_bind_matrix3d(context, owner, other) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_matrix3d_set(foreign, first, &b) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_matrix3d_set(context, first, &invalid) == FVM_INVALID_ARGUMENT &&
        attached(context, owner, first, a, 10, 20), "invalid or foreign argument preserves state") ||
        !sweep(context, owner, first, second, a, b, 0) ||
        !check(!first->resource_result_valid && attached(context, owner, second, b, 50, 60),
            "replacement detaches and binds") ||
        !sweep(context, owner, second, 0, b, a, 1) ||
        !check(attached(context, owner, second, a, 10, 20), "mutation publishes all coefficients") ||
        !sweep(context, owner, second, 0, a, b, 2))
    {
        return false;
    }
    out = second;
    FVM_Affine flat;
    int requested = 0;
    return check(!second->resource_result_valid &&
        fvm_scene3d_clip_get_matrix3d(context, owner, &out) == FVM_NOT_FOUND && out == second &&
        fvm_movieclip_get_matrix(context, owner, &flat) == FVM_OK && flat.x0 == 7 && flat.y0 == 8 &&
        fvm_scene3d_matrix3d_set(context, second, &invalid) == FVM_OK &&
        fvm_scene3d_clip_bind_matrix3d(context, other, second) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_matrix3d_set(context, second, &b) == FVM_OK &&
        fvm_scene3d_clip_bind_matrix3d(context, other, second) == FVM_OK &&
        fvm_stage_take_update(context, &requested) == FVM_OK && requested &&
        attached(context, other, second, b, 50, 60), "detach, nonfinite detached values and reuse");
}


/* [GC:] EN: Run one complete owner pass in context. For a non-null worker probe,
 * require a real submitted and committed job rather than a synchronous fallback.
 * RU: Провести один полный проход владельца context. Если задан worker, проверить
 * действительную отправку и применение задания без синхронного отката. */
bool collect(FVM_Context *context, Probe *worker)
{
    if (!worker)
    {
        return fvm_gc_collect(context, 0) == FVM_OK;
    }
    FVM_GCBackgroundStats before, after;
    fvm_gc_background_stats(context, &before);
    fvm_port_sync_lock(worker->sync);
    worker->awake = false;
    fvm_port_sync_unlock(worker->sync);
    for (size_t i = 0; i < 16 * FVM_GC_CAPTURE_ROW_LIMIT; ++i)
    {
        FVM_Object *garbage = 0;
        if (fvm_object_create(context, &garbage) != FVM_OK)
        {
            return false;
        }
    }
    int more = 0;
    do
    {
        if (fvm_gc_background_step(context, &more) != FVM_OK)
        {
            return false;
        }
    } while (more);
    fvm_gc_background_stats(context, &after);
    if (!after.pending || after.submitted != before.submitted + 1)
    {
        return false;
    }
    fvm_port_sync_lock(worker->sync);
    for (unsigned int attempt = 0; !worker->awake && attempt < 30; ++attempt)
    {
        fvm_port_sync_wait_ms(worker->sync, 100);
    }
    const bool ready = worker->awake;
    fvm_port_sync_unlock(worker->sync);
    if (!ready || fvm_gc_background_step(context, 0) != FVM_OK)
    {
        return false;
    }
    fvm_gc_background_stats(context, &after);
    return !after.pending && after.completed == before.completed + 1 && after.detached > before.detached;
}


/* [GC:] EN: Verify both directions separately and then retire an unreachable cycle.
 * RU: Проверить оба направления раздельно, затем удалить недостижимый цикл. */
bool lifetime(FVM_Context *context, Probe *worker)
{
    FVM_Scene3DMatrix pose;
    const FVM_Affine affine = {1, 0, 0, 1, 1, 2};
    if (fvm_scene3d_from_affine(&affine, &pose) != FVM_OK)
    {
        return false;
    }
    FVM_Object *owner = clip(context, "cycle");
    FVM_Object *value = matrix(context, pose);
    if (!owner || !value || fvm_scene3d_clip_bind_matrix3d(context, owner, value) != FVM_OK)
    {
        return false;
    }
    FVM_WeakObjectRef observed_clip(*owner);
    FVM_WeakObjectRef observed_matrix(*value);
    if (!check(fvm_gc_unpin(context, value) == FVM_OK && collect(context, worker) &&
        observed_clip.get() && observed_matrix.get(), "clip retains matrix") ||
        !check(fvm_gc_pin(context, value) == FVM_OK && fvm_gc_unpin(context, owner) == FVM_OK &&
            collect(context, worker) && observed_clip.get() && observed_matrix.get(),
            "matrix retains clip") ||
        !check(fvm_scene3d_clip_set_pose(context, owner, 0) == FVM_OK && collect(context, worker) &&
            !observed_clip.get() && observed_matrix.get(), "detach retires clip") ||
        !check(fvm_gc_unpin(context, value) == FVM_OK && collect(context, worker) &&
            !observed_matrix.get(), "retire detached matrix"))
    {
        return false;
    }
    owner = clip(context, "unreachable");
    value = matrix(context, pose);
    if (!owner || !value || fvm_scene3d_clip_bind_matrix3d(context, owner, value) != FVM_OK)
    {
        return false;
    }
    FVM_WeakObjectRef cycle_clip(*owner);
    FVM_WeakObjectRef cycle_matrix(*value);
    return check(fvm_gc_unpin(context, owner) == FVM_OK && fvm_gc_unpin(context, value) == FVM_OK &&
        collect(context, worker) && !cycle_clip.get() && !cycle_matrix.get(), "retire unreachable cycle");
}


/* [GC:] EN: Run the graph oracle for the selected collector and string policy.
 * RU: Проверить граф для выбранного сборщика и режима строк. */
bool gc_case(FVM_Runtime *runtime, bool background, int strings)
{
    FVM_Context *context = 0;
    Probe worker;
    worker.sync = fvm_port_sync_create();
    worker.awake = false;
    bool ok = worker.sync && fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_gc_string_mode(context, strings) == FVM_OK;
    if (ok && background)
    {
        fvm_gc_background_notify(context, wake, &worker);
        ok = fvm_gc_mode(context, 100) == FVM_OK;
    }
    if (ok)
    {
        ok = lifetime(context, background ? &worker : 0);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (worker.sync)
    {
        fvm_port_sync_destroy(worker.sync);
    }
    return ok;
}
}


/* [GC:] EN: Validate C ABI and both actual GC paths before destroying the runtime.
 * RU: Проверить C ABI и оба реальных пути GC до уничтожения runtime. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *foreign = 0;
    bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_context_create(runtime, &foreign) == FVM_OK;
    if (ok)
    {
        ok = transactions(context, foreign);
    }
    if (foreign)
    {
        fvm_context_destroy(foreign);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    for (unsigned int background = 0; ok && background < 2; ++background)
    {
        for (int strings = FVM_GC_STRINGS_ARENA; ok && strings <= FVM_GC_STRINGS_TRACED; ++strings)
        {
            ok = gc_case(runtime, background != 0, strings);
        }
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    if (ok)
    {
        std::puts("PASS Matrix3D attachment ownership, transactional allocation failures, full and background GC");
    }
    return ok ? 0 : 1;
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify local camera copies, nearest ancestors, proxy lifetime and
 * failure-atomic publication across all native allocation boundaries.
 * RU: Проверить копии камер, ближайших предков, время жизни обёрток
 * и атомарность публикации при отказах всех нативных выделений.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "flashvm/stage.h"
#include "../src/avm2/perspective.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/core/runtime.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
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


/* EN: Provide a precise failure label without skipping cleanup.
 * RU: Сообщить точную причину отказа, не пропуская очистку. */
bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "scene3d projection: %s\n", description);
    }
    return good;
}


/* EN: Compare independent numeric settings and resolved surface width.
 * RU: Сравнить независимые параметры и найденную ширину поверхности. */
bool matches(FVM_Context *context, FVM_Object *clip, bool inherit,
             const FVM_Scene3DProjection &expected, double expected_width)
{
    FVM_Scene3DProjection projection;
    double width = 0;
    const FVM_Result status = inherit ?
        fvm_scene3d_clip_resolve_projection(context, clip, &projection, &width) :
        fvm_scene3d_clip_get_projection(context, clip, &projection, &width);
    return status == FVM_OK && width == expected_width &&
        projection.field_of_view == expected.field_of_view &&
        projection.center_x == expected.center_x && projection.center_y == expected.center_y;
}


/* EN: Validate context-free camera conversions and untouched outputs.
 * RU: Проверить преобразования камеры без контекста и сохранение выходов. */
bool numeric()
{
    const FVM_Scene3DProjection projection = {55, 250, 250};
    FVM_Scene3DCamera camera = {1, 2, 3};
    double angle = 99;
    if (!check(fvm_scene3d_projection_to_camera(&projection, 500, &camera) == FVM_OK &&
        std::fabs(camera.focal - 480.24554443359375) < 0.0001 &&
        camera.x == 250 && camera.y == 250 &&
        fvm_scene3d_projection_from_focal(500, 250, &angle) == FVM_OK &&
        std::fabs(angle - 90) < 1e-10, "independent numeric reference"))
    {
        return false;
    }
    const FVM_Scene3DProjection invalid = {0, 0, 0};
    const FVM_Scene3DProjection nonfinite = {55, std::numeric_limits<double>::quiet_NaN(), 0};
    angle = 99;
    return check(fvm_scene3d_projection_to_camera(&invalid, 500, &camera) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_projection_to_camera(&nonfinite, 500, &camera) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_projection_to_camera(&projection, 0, &camera) == FVM_INVALID_ARGUMENT &&
        camera.x == 250 && camera.y == 250 &&
        fvm_scene3d_projection_from_focal(500, 0, &angle) == FVM_INVALID_ARGUMENT &&
        angle == 99, "invalid projection does not write output");
}


/* [GC:] EN: Run every allocation boundary during first attachment and replacement.
 * No partial snapshot or redraw may escape a failed publication.
 * RU: Проверить все границы выделения при первой установке и замене.
 * При отказе публикации не допускаются частичная копия и запрос вывода. */
bool sweep(FVM_Context *context, FVM_Object *clip, const FVM_Scene3DProjection *previous,
           const FVM_Scene3DProjection &next, double width)
{
    for (long attempt = 0; attempt < 128; ++attempt)
    {
        int requested = -1;
        if (fvm_stage_take_update(context, &requested) != FVM_OK)
        {
            return false;
        }
        allocation_allowance = attempt;
        const FVM_Result status = fvm_scene3d_clip_set_projection(context, clip, &next);
        allocation_allowance = -1;
        if (status == FVM_OK)
        {
            return check(attempt > 0 && matches(context, clip, false, next, width) &&
                fvm_stage_get_update(context, &requested) == FVM_OK && requested,
                "successful publication requests redraw");
        }
        FVM_Scene3DProjection untouched = {1, 2, 3};
        double surface = -1;
        if (!check(status == FVM_OUT_OF_MEMORY &&
            (previous ? matches(context, clip, false, *previous, width) :
                fvm_scene3d_clip_get_projection(context, clip, &untouched, &surface) == FVM_NOT_FOUND &&
                surface == -1 && untouched.field_of_view == 1) &&
            fvm_stage_get_update(context, &requested) == FVM_OK && !requested &&
            fvm_gc_collect(context, 0) == FVM_OK, "allocation rollback preserves projection and redraw"))
        {
            return false;
        }
    }
    return check(false, "allocation sweep exceeded bound");
}


/* [GC:] EN: Create a real native parent edge and borrow its managed child.
 * RU: Создать настоящую нативную связь родителя и заимствовать потомка. */
FVM_Object *child_of(FVM_Context *context, FVM_Object *parent)
{
    FVM_Value args[2], result;
    if (fvm_value_string(args, "child") != FVM_OK)
    {
        return 0;
    }
    fvm_value_number(args + 1, 1);
    return fvm_object_call(context, parent, "createEmptyMovieClip", 2, args, &result) == FVM_OK &&
        result.type == FVM_VALUE_OBJECT ? result.object : 0;
}


/* [GC:] EN: Check a singular source root, nearest in-subtree camera, foreign
 * root, flat absence and transactional outputs. Restore authored state.
 * RU: Проверить вырожденный корень источника, ближайшую камеру поддерева,
 * чужой корень, плоское поддерево и выходы при отказе. Восстановить состояние. */
bool subtree(FVM_Context *context, FVM_Context *foreign, FVM_Object *root,
             FVM_Object *child, FVM_Object *leaf)
{
    const FVM_Affine singular = {0, 0, 0, 0, 80, 90};
    const FVM_Affine translation = {1, 0, 0, 1, 5, 7};
    const FVM_Scene3DProjection external = {75, 99, 88};
    const FVM_Scene3DProjection local = {90, 12.5, -4.25};
    FVM_Scene3DMatrix parent, pose, output;
    FVM_Scene3DCamera camera = {-1, -2, -3};
    if (!check(fvm_scene3d_from_affine(&singular, &parent) == FVM_OK &&
        fvm_scene3d_from_affine(&translation, &pose) == FVM_OK &&
        fvm_scene3d_clip_set_pose(context, child, &parent) == FVM_OK &&
        fvm_scene3d_clip_set_projection(context, root, &external) == FVM_OK &&
        fvm_scene3d_clip_set_projection(context, child, &local) == FVM_OK,
        "subtree setup"))
    {
        return false;
    }
    output = parent;
    if (!check(fvm_scene3d_clip_subtree_projection_state(context, leaf, child, 1, &output, &camera) == FVM_NOT_FOUND &&
        std::memcmp(&output, &parent, sizeof(output)) == 0 && camera.focal == -3,
        "exclude root pose, no flat camera query"))
    {
        return false;
    }
    pose.values[14] = 100;
    if (!check(fvm_scene3d_clip_set_pose(context, leaf, &pose) == FVM_OK &&
        fvm_scene3d_clip_subtree_projection_state(context, leaf, child, 1, &output, &camera) == FVM_OK &&
        std::memcmp(&output, &pose, sizeof(output)) == 0 && camera.x == 12.5 &&
        camera.y == -4.25 && std::fabs(camera.focal - 250) < 1e-5,
        "singular source ignored, descendant pose and local camera"))
    {
        return false;
    }
    const FVM_Scene3DCamera saved = camera;
    if (!check(fvm_scene3d_clip_subtree_projection_state(context, child, leaf, 0, &output, &camera) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_subtree_projection_state(foreign, leaf, child, 1, &output, &camera) == FVM_INVALID_ARGUMENT &&
        std::memcmp(&output, &pose, sizeof(output)) == 0 && std::memcmp(&camera, &saved, sizeof(camera)) == 0,
        "wrong ancestor and foreign context rollback"))
    {
        return false;
    }
    return check(fvm_scene3d_clip_set_projection(context, child, 0) == FVM_OK &&
        fvm_scene3d_clip_subtree_projection_state(context, leaf, child, 1, &output, &camera) == FVM_OK &&
        camera.x == 250 && camera.y == 250 &&
        fvm_scene3d_clip_set_projection(context, root, 0) == FVM_OK &&
        fvm_scene3d_clip_set_pose(context, child, 0) == FVM_OK &&
        fvm_scene3d_clip_set_pose(context, leaf, 0) == FVM_OK, "external camera ignored and restore");
}


/* [GC:] EN: Test the nearest native camera, defaults, clearing, and proxy retention.
 * RU: Проверить ближайшую нативную камеру, значения по умолчанию, удаление и удержание обёрткой. */
bool exercise(FVM_Context *context, FVM_Context *foreign)
{
    const FVM_Scene3DProjection defaults = {55, 250, 250};
    const FVM_Scene3DProjection first = {90, 12.5, -4.25};
    const FVM_Scene3DProjection second = {75, -100, 19.5};
    FVM_Object *root = 0, *stage = 0, *detached = 0;
    if (!check(fvm_standard_install(context) == FVM_OK &&
        fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_movieclip_create(context, "root", 1, &root) == FVM_OK &&
        fvm_gc_pin(context, root) == FVM_OK, "native root"))
    {
        return false;
    }
    /* EN: Exercise the default native root without a loaded SWF; the real
     * authored dimensions are tested by the independent ASC fixture.
     * RU: Проверить нативный корень без загруженного SWF; действительные
     * размеры кадра проверяет независимый тест ASC. */
    context->swf_root = root;
    FVM_Object *child = child_of(context, root);
    FVM_Object *grandchild = child ? child_of(context, child) : 0;
    FVM_Scene3DProjection untouched = {1, 2, 3};
    double width = -1;
    if (!check(child && grandchild && fvm_avm2::main_stage(context, true, stage) == FVM_OK && stage &&
        matches(context, root, false, defaults, 500) && matches(context, stage, false, defaults, 500) &&
        fvm_scene3d_clip_get_projection(context, child, &untouched, &width) == FVM_NOT_FOUND &&
        width == -1 && untouched.field_of_view == 1 &&
        matches(context, grandchild, true, defaults, 500), "separate defaults, local absence and inherited root"))
    {
        return false;
    }
    FVM_Scene3DProjection authored = first;
    if (!sweep(context, child, 0, authored, 500))
    {
        return false;
    }
    authored.center_x = -999;
    if (!check(matches(context, grandchild, true, first, 500), "nearest explicit camera and copied input") ||
        !sweep(context, child, &first, second, 500))
    {
        return false;
    }
    authored = second;
    authored.center_x = 999;
    if (!check(matches(context, child, false, second, 500) &&
        fvm_scene3d_clip_set_projection(context, stage, &first) == FVM_OK &&
        matches(context, stage, false, first, 500) &&
        matches(context, root, false, defaults, 500) &&
        fvm_scene3d_clip_set_projection(context, root, &first) == FVM_OK &&
        matches(context, grandchild, true, second, 500) &&
        fvm_scene3d_clip_set_projection(context, child, 0) == FVM_OK &&
        matches(context, grandchild, true, first, 500) &&
        fvm_scene3d_clip_set_projection(context, root, 0) == FVM_OK &&
        fvm_scene3d_clip_set_projection(context, stage, 0) == FVM_OK &&
        matches(context, grandchild, true, defaults, 500), "copy, override and clear"))
    {
        return false;
    }
    if (!subtree(context, foreign, root, child, grandchild))
    {
        return false;
    }
    context->stage_scale_mode = FVM_STAGE_NO_SCALE;
    if (!check(fvm_stage_set_viewport(context, 640, 480) == FVM_OK &&
        matches(context, root, false, defaults, 640) && matches(context, stage, false, defaults, 500) &&
        fvm_scene3d_clip_set_projection(context, child, &second) == FVM_OK &&
        matches(context, child, false, second, 640) &&
        fvm_scene3d_clip_get_projection(foreign, child, &untouched, &width) == FVM_INVALID_ARGUMENT &&
        width == -1 && fvm_scene3d_clip_set_projection(foreign, child, &first) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_get_projection(context, child, 0, &width) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_set_projection(context, child, &authored) == FVM_OK &&
        matches(context, child, false, authored, 640), "width policy and context isolation"))
    {
        return false;
    }

    /* [GC:] EN: A proxy keeps a detached clip alive, but the clip never retains
     * the proxy. The caller receives a distinct wrapper for each read.
     * RU: Обёртка удерживает отдельный клип, но клип не удерживает обёртку.
     * Каждое чтение возвращает новый объект. */
    FVM_Value proxy, another;
    if (!check(fvm_movieclip_create(context, "detached", 1, &detached) == FVM_OK &&
        fvm_gc_pin(context, detached) == FVM_OK &&
        fvm_scene3d_clip_resolve_projection(context, detached, &untouched, &width) == FVM_NOT_FOUND &&
        fvm_scene3d_clip_set_projection(context, detached, &first) == FVM_OK &&
        fvm_avm2::read_projection_transform(*detached, proxy) == FVM_OK &&
        fvm_gc_pin(context, proxy.object) == FVM_OK &&
        fvm_avm2::read_projection_transform(*detached, another) == FVM_OK &&
        proxy.object != another.object && proxy.object->resource_result_valid &&
        proxy.object->resource_result.object == detached &&
        fvm_gc_unpin(context, detached) == FVM_OK &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        matches(context, detached, false, first, 640) &&
        fvm_gc_unpin(context, proxy.object) == FVM_OK, "bound proxy retains detached target"))
    {
        return false;
    }
    return fvm_gc_unpin(context, root) == FVM_OK;
}
}


/* [GC:] EN: Keep the two contexts until native and numeric tests finish.
 * RU: Удерживать оба контекста до завершения нативных и числовых проверок. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *foreign = 0;
    bool ok = numeric() && fvm_config_init(&config) == FVM_OK &&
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
        std::puts("PASS local/ancestor/subtree projection, defaults, proxy GC and allocation rollback");
    }
    return ok ? 0 : 1;
}

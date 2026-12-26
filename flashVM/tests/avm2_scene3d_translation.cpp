/* Copyright (c) 2026 bhgv
 * [GC:] EN: Test scalar translation promotion and atomic live Matrix3D mutation.
 * RU: Проверить переход в 3D при переносе и атомарную запись живой Matrix3D.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "../src/core/runtime.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/stage.h"
#include "../src/avm2/matrix3d.hpp"
#include "../src/capi/scene3d_clip_state.hpp"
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


/* EN: Identify a failed contract without aborting context cleanup.
 * RU: Указать нарушенный контракт, не прерывая очистку контекста. */
bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "scene3d translation: %s\n", description);
    }
    return good;
}


/* EN: Read affine coefficients without requiring exact trigonometric rounding.
 * RU: Сверить affine без требования точного округления тригонометрии. */
bool affine_matches(FVM_Context *context, FVM_Object *clip, const FVM_Affine &expected)
{
    FVM_Affine value;
    if (fvm_movieclip_get_matrix(context, clip, &value) != FVM_OK)
    {
        return false;
    }
    return std::fabs(value.xx - expected.xx) < 1e-6 && std::fabs(value.yx - expected.yx) < 1e-6 &&
        std::fabs(value.xy - expected.xy) < 1e-6 && std::fabs(value.yy - expected.yy) < 1e-6 &&
        value.x0 == expected.x0 && value.y0 == expected.y0;
}


/* EN: Compare all coefficients and independent XY fallback.
 * RU: Сверить все коэффициенты и независимую affine XY. */
bool pose_matches(FVM_Context *context, FVM_Object *clip, const FVM_Scene3DMatrix &expected)
{
    FVM_Scene3DMatrix pose;
    const FVM_Affine affine = {expected.values[0], expected.values[1], expected.values[4],
        expected.values[5], expected.values[12], expected.values[13]};
    if (fvm_scene3d_clip_get_pose(context, clip, &pose) != FVM_OK ||
        std::memcmp(&pose, &expected, sizeof(pose)) != 0 || !affine_matches(context, clip, affine))
    {
        return false;
    }
    for (unsigned int axis = 0; axis < FVM_SCENE3D_AXIS_COUNT; ++axis)
    {
        double value = -1;
        if (fvm_scene3d_clip_get_translation(context, clip, axis, &value) != FVM_OK ||
            value != pose.values[12 + axis])
        {
            return false;
        }
    }
    return true;
}


/* EN: Compare authoring state without inspecting padding or invalid fields.
 * RU: Сравнить состояние скалярных свойств без чтения padding или неверных полей. */
bool same_basis(const fvm_avm2::SpatialBasisState &a, const fvm_avm2::SpatialBasisState &b)
{
    if (a.valid != b.valid)
    {
        return false;
    }
    if (!a.valid)
    {
        return true;
    }
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (a.rotation[i] != b.rotation[i] || a.scale[i] != b.scale[i] ||
            a.direction[i].x != b.direction[i].x || a.direction[i].y != b.direction[i].y ||
            a.direction[i].z != b.direction[i].z)
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Exercise every allocation boundary during first Z promotion or
 * subsequent translation mutation. No partial pose, affine or redraw on failure.
 * RU: Проверить каждую границу выделения при первом Z и изменении переноса.
 * При отказе нет частичного изменения позы, affine или флага вывода. */
bool sweep(FVM_Context *context, FVM_Object *clip, unsigned int axis, double value,
           const FVM_Affine &flat, const FVM_Scene3DMatrix *previous, FVM_Object *live,
           FVM_Result (*write)(FVM_Context *, FVM_Object *, unsigned int, double) = fvm_scene3d_clip_set_translation)
{
    for (long attempt = 0; attempt < 128; ++attempt)
    {
        int requested = -1;
        if (fvm_stage_take_update(context, &requested) != FVM_OK)
        {
            return false;
        }
        fvm_avm2::SpatialBasisState old_basis;
        if (live)
        {
            old_basis = fvm_avm2::matrix3d_spatial_basis(*live);
        }
        allocation_allowance = attempt;
        const FVM_Result status = write(context, clip, axis, value);
        allocation_allowance = -1;
        if (status == FVM_OK)
        {
            return check(attempt > 0 && fvm_stage_get_update(context, &requested) == FVM_OK &&
                requested, "successful sweep requests redraw");
        }
        FVM_Object *current = 0;
        FVM_Scene3DMatrix untouched;
        if (!check(status == FVM_OUT_OF_MEMORY &&
            (previous ? pose_matches(context, clip, *previous) &&
                fvm_scene3d_clip_get_matrix3d(context, clip, &current) == FVM_OK &&
                current == live && same_basis(old_basis, fvm_avm2::matrix3d_spatial_basis(*live)) :
                fvm_scene3d_clip_get_pose(context, clip, &untouched) == FVM_NOT_FOUND &&
                affine_matches(context, clip, flat)) &&
            fvm_stage_get_update(context, &requested) == FVM_OK && !requested &&
            fvm_gc_collect(context, 0) == FVM_OK, "allocation rollback leaves pose, ownership, affine and redraw"))
        {
            return false;
        }
    }
    return check(false, "allocation sweep exceeded bound");
}


/* [GC:] EN: Verify numeric-only poses stay independent until explicitly borrowed.
 * RU: Проверить независимость числовой позы вплоть до явного заимствования. */
bool numeric_pose(FVM_Context *context, FVM_Object *clip, const FVM_Affine &flat, FVM_Scene3DMatrix pose)
{
    if (!check(fvm_scene3d_clip_set_transform(context, clip, &flat, 0) == FVM_OK &&
        fvm_scene3d_clip_set_pose(context, clip, &pose) == FVM_OK &&
        affine_matches(context, clip, flat), "independent numeric pose"))
    {
        return false;
    }
    FVM_Object *data = 0;
    if (!check(fvm_movieclip_storage::state(clip, data) == FVM_OK, "private clip state"))
    {
        return false;
    }
    const fvm_detail::string key(fvm_scene3d_detail::PoseKey);
    const fvm_movieclip_storage::Properties::const_iterator field = data->properties.find(key);
    if (!check(field != data->properties.end() && field->second.type == FVM_VALUE_OBJECT,
        "private snapshot edge"))
    {
        return false;
    }
    FVM_Object *snapshot = field->second.object;
    pose.values[14] = -70;
    if (!check(snapshot && !snapshot->resource_result_valid &&
        fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_Z, -70) == FVM_OK &&
        data->properties.find(key) != data->properties.end() &&
        data->properties.find(key)->second.object == snapshot && !snapshot->resource_result_valid &&
        pose_matches(context, clip, pose), "private snapshot updates without silently acquiring a reverse edge"))
    {
        return false;
    }
    FVM_Object *borrowed = 0;
    return check(fvm_scene3d_clip_get_matrix3d(context, clip, &borrowed) == FVM_OK &&
        borrowed == snapshot && borrowed->resource_result_valid && borrowed->resource_result.object == clip &&
        fvm_gc_collect(context, 0) == FVM_OK && pose_matches(context, clip, pose), "activate updated snapshot");
}


/* [GC:] EN: Cover 2D fallback, finite guard, promotion, all translations and reset.
 * RU: Проверить прежний путь 2D, конечность, перевод, три переноса и сброс. */
bool exercise(FVM_Context *context, FVM_Context *foreign)
{
    const FVM_Affine flat = {2, 1, 3, 4, 10, 20};
    FVM_Object *clip = 0;
    FVM_Scene3DMatrix pose, expected;
    FVM_Affine readback;
    if (!check(fvm_standard_install(context) == FVM_OK &&
        fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_movieclip_create(context, "translation", 1, &clip) == FVM_OK &&
        fvm_gc_pin(context, clip) == FVM_OK &&
        fvm_movieclip_set_matrix(context, clip, &flat) == FVM_OK &&
        fvm_movieclip_get_matrix(context, clip, &readback) == FVM_OK &&
        fvm_scene3d_from_affine(&readback, &expected) == FVM_OK, "create clip and authored shear"))
    {
        return false;
    }
    double position = 123;
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    if (!check(fvm_scene3d_clip_get_translation(context, clip, FVM_SCENE3D_AXIS_X, &position) == FVM_NOT_FOUND &&
        position == 123 && fvm_scene3d_clip_get_translation(context, clip, FVM_SCENE3D_AXIS_Y, &position) == FVM_NOT_FOUND &&
        position == 123 && fvm_scene3d_clip_get_translation(context, clip, FVM_SCENE3D_AXIS_Z, &position) == FVM_OK &&
        position == 0 &&
        fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_X, inf) == FVM_NOT_FOUND &&
        fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_Y, 42) == FVM_NOT_FOUND &&
        fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_Z, nan) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_Z, inf) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_get_pose(context, clip, &pose) == FVM_NOT_FOUND &&
        affine_matches(context, clip, flat), "2D reads and writes preserve historical affine route") ||
        !sweep(context, clip, FVM_SCENE3D_AXIS_Z, 0, flat, 0, 0) ||
        !check(pose_matches(context, clip, expected), "zero Z promotes affine, retaining shear"))
    {
        return false;
    }
    FVM_Object *live = 0, *again = 0;
    if (!check(fvm_scene3d_clip_get_matrix3d(context, clip, &live) == FVM_OK &&
        live && fvm_gc_pin(context, live) == FVM_OK, "borrow and pin exact matrix") ||
        !sweep(context, clip, FVM_SCENE3D_AXIS_X, 1.25, flat, &expected, live))
    {
        return false;
    }
    expected.values[12] = 1.25f;
    if (!check(pose_matches(context, clip, expected) &&
        fvm_scene3d_clip_get_matrix3d(context, clip, &again) == FVM_OK && again == live,
        "change X without replacing matrix") ||
        !sweep(context, clip, FVM_SCENE3D_AXIS_Y, -4.5, flat, &expected, live))
    {
        return false;
    }
    expected.values[13] = -4.5f;
    if (!check(pose_matches(context, clip, expected), "change Y only") ||
        !sweep(context, clip, FVM_SCENE3D_AXIS_Z, -250, flat, &expected, live))
    {
        return false;
    }
    expected.values[14] = -250;
    position = 999;
    if (!check(pose_matches(context, clip, expected) &&
        fvm_scene3d_clip_get_translation(foreign, clip, FVM_SCENE3D_AXIS_Z, &position) == FVM_INVALID_ARGUMENT &&
        position == 999 && fvm_scene3d_clip_get_translation(context, clip, FVM_SCENE3D_AXIS_COUNT, &position) == FVM_INVALID_ARGUMENT &&
        position == 999 && fvm_scene3d_clip_get_translation(context, clip, FVM_SCENE3D_AXIS_Z, 0) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_set_translation(foreign, clip, FVM_SCENE3D_AXIS_Z, 1) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_X, std::numeric_limits<double>::max()) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_Z, nan) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_COUNT, 1) == FVM_INVALID_ARGUMENT &&
        pose_matches(context, clip, expected), "foreign, invalid axis and nonfinite inputs preserve prior pose"))
    {
        return false;
    }
    expected.values[12] = 80;
    expected.values[13] = 90;
    expected.values[14] = 100;
    if (!check(fvm_scene3d_matrix3d_set(context, live, &expected) == FVM_OK &&
        pose_matches(context, clip, expected), "matrix mutation visible in all coordinates") ||
        !numeric_pose(context, clip, flat, expected) ||
        !check(!live->resource_result_valid && fvm_gc_unpin(context, live) == FVM_OK &&
            fvm_scene3d_clip_set_transform(context, clip, &flat, 0) == FVM_OK &&
            fvm_scene3d_clip_get_translation(context, clip, FVM_SCENE3D_AXIS_Z, &position) == FVM_OK &&
            position == 0 && affine_matches(context, clip, flat), "detach and return to 2D"))
    {
        return false;
    }
    return fvm_gc_unpin(context, clip) == FVM_OK;
}

/* EN: Compare one scalar in double precision (angles and column lengths).
 * RU: Сравнить один скаляр с двойной точностью (углы и длины столбцов). */
bool scalar_is(FVM_Context *context, FVM_Object *clip, bool angle,
               unsigned int axis, double expected)
{
    double actual = 999;
    const FVM_Result status = angle ? fvm_scene3d_clip_get_rotation(context, clip, axis, &actual) :
        fvm_scene3d_clip_get_scale(context, clip, axis, &actual);
    return status == FVM_OK && std::fabs(actual - expected) < 1e-6;
}


/* [GC:] EN: Exercise shared scale/rotation transactions, zero-scale recovery,
 * matrix-side invalidation, affine fallback and fixed homogeneous coefficients.
 * RU: Проверить общие транзакции масштаба/поворота, восстановление после нуля,
 * сброс состояния при изменении матрицы, affine и сохранение однородной строки. */
bool basis_exercise(FVM_Context *context, FVM_Context *foreign)
{
    const FVM_Affine flat = {1, 0, 0, 1, 10, 20};
    FVM_Object *clip = 0, *live = 0;
    FVM_Scene3DMatrix pose, before;
    double untouched = 99;
    if (!check(fvm_movieclip_create(context, "basis", 1, &clip) == FVM_OK &&
        fvm_gc_pin(context, clip) == FVM_OK &&
        fvm_movieclip_set_matrix(context, clip, &flat) == FVM_OK &&
        scalar_is(context, clip, false, 2, 1) && scalar_is(context, clip, true, 0, 0) &&
        scalar_is(context, clip, true, 1, 0) &&
        fvm_scene3d_clip_get_scale(context, clip, 0, &untouched) == FVM_NOT_FOUND &&
        fvm_scene3d_clip_get_rotation(context, clip, 2, &untouched) == FVM_NOT_FOUND && untouched == 99 &&
        fvm_scene3d_clip_set_scale(context, clip, 0, 2) == FVM_NOT_FOUND &&
        fvm_scene3d_clip_set_rotation(context, clip, 2, 90) == FVM_NOT_FOUND &&
        fvm_scene3d_clip_get_pose(context, clip, &pose) == FVM_NOT_FOUND,
        "affine scale and angle defaults retain 2D") ||
        !sweep(context, clip, 2, 1, flat, 0, 0, fvm_scene3d_clip_set_scale))
    {
        return false;
    }
    if (!check(fvm_scene3d_clip_get_matrix3d(context, clip, &live) == FVM_OK &&
        fvm_gc_pin(context, live) == FVM_OK &&
        fvm_scene3d_clip_get_pose(context, clip, &before) == FVM_OK, "scaleZ promotes") ||
        !sweep(context, clip, 0, -2, flat, &before, live, fvm_scene3d_clip_set_scale) ||
        !check(scalar_is(context, clip, false, 0, -2) &&
            fvm_scene3d_clip_get_pose(context, clip, &before) == FVM_OK &&
            before.values[0] == -2, "signed X scale") ||
        !sweep(context, clip, 1, 110, flat, &before, live, fvm_scene3d_clip_set_rotation))
    {
        return false;
    }
    if (!check(scalar_is(context, clip, true, 1, 110) &&
        scalar_is(context, clip, false, 0, -2) &&
        fvm_scene3d_clip_set_scale(context, clip, 0, 0) == FVM_OK &&
        fvm_scene3d_clip_set_rotation(context, clip, 1, 450) == FVM_OK &&
        scalar_is(context, clip, true, 1, 90) &&
        fvm_scene3d_clip_set_translation(context, clip, 2, 70) == FVM_OK &&
        fvm_scene3d_clip_set_scale(context, clip, 0, -3) == FVM_OK &&
        scalar_is(context, clip, false, 0, -3) &&
        fvm_scene3d_clip_get_pose(context, clip, &pose) == FVM_OK &&
        std::fabs(pose.values[0]) < 1e-6 && std::fabs(pose.values[2] - 3) < 1e-6 &&
        pose.values[12] == 10 && pose.values[13] == 20 && pose.values[14] == 70,
        "restore collapsed signed scale across angle and translation edits"))
    {
        return false;
    }

    /* EN: A raw sheared projective matrix replaces the cached decomposition.
     * RU: Исходная проективная матрица со сдвигом заменяет сохранённое разложение. */
    const FVM_Scene3DMatrix shear = {{
        2, 0, 0, 0.125f, 3, 4, 0, -0.25f, 0, 0, -5, 0.5f, 11, 12, 13, 1
    }};
    if (!check(fvm_scene3d_matrix3d_set(context, live, &shear) == FVM_OK &&
        scalar_is(context, clip, false, 0, 2) && scalar_is(context, clip, false, 1, 5) &&
        scalar_is(context, clip, false, 2, -5) && scalar_is(context, clip, true, 1, 0) &&
        fvm_scene3d_clip_set_scale(context, clip, 1, 10) == FVM_OK &&
        fvm_scene3d_clip_get_pose(context, clip, &pose) == FVM_OK,
        "raw linear change invalidates authoring cache and preserves shear scale"))
    {
        return false;
    }
    FVM_Scene3DMatrix scaled = shear;
    scaled.values[4] = 6;
    scaled.values[5] = 8;
    if (!check(pose_matches(context, clip, scaled) &&
        fvm_scene3d_clip_set_rotation(context, clip, 2, -270) == FVM_OK &&
        scalar_is(context, clip, true, 2, 90) &&
        fvm_scene3d_clip_get_pose(context, clip, &pose) == FVM_OK &&
        std::fabs(pose.values[0]) < 1e-6 && std::fabs(pose.values[1] - 2) < 1e-6 &&
        std::fabs(pose.values[4] + 8) < 1e-6 && std::fabs(pose.values[5] - 6) < 1e-6 &&
        pose.values[3] == shear.values[3] && pose.values[7] == shear.values[7] &&
        pose.values[11] == shear.values[11] && pose.values[15] == shear.values[15] &&
        pose.values[12] == 11 && pose.values[13] == 12 && pose.values[14] == 13,
        "rotate sheared block without changing translation or homogeneous row"))
    {
        return false;
    }
    before = pose;
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    FVM_Object *again = 0;
    if (!check(fvm_scene3d_clip_set_rotation(context, clip, 1, nan) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_set_scale(context, clip, 0, inf) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_set_scale(context, clip, 3, 1) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_get_scale(foreign, clip, 2, &untouched) == FVM_INVALID_ARGUMENT &&
        untouched == 99 && pose_matches(context, clip, before) &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_scene3d_clip_get_matrix3d(context, clip, &again) == FVM_OK && again == live,
        "invalid scalars preserve matrix/metadata; GC retains live identity"))
    {
        return false;
    }
    /* EN: Translation-only Matrix3D writes do not forget the authored sign.
     * RU: Изменение лишь переноса через Matrix3D не забывает заданный знак. */
    if (!check(fvm_scene3d_clip_set_scale(context, clip, 0, -4) == FVM_OK &&
        fvm_scene3d_clip_get_pose(context, clip, &pose) == FVM_OK, "negative authored scale"))
    {
        return false;
    }
    pose.values[14] = -21;
    return check(fvm_scene3d_matrix3d_set(context, live, &pose) == FVM_OK &&
        scalar_is(context, clip, false, 0, -4) &&
        fvm_scene3d_clip_set_transform(context, clip, &flat, 0) == FVM_OK &&
        scalar_is(context, clip, false, 2, 1) &&
        fvm_scene3d_clip_set_rotation(context, clip, 0, 0) == FVM_OK &&
        fvm_scene3d_clip_get_pose(context, clip, &pose) == FVM_OK &&
        fvm_gc_unpin(context, live) == FVM_OK && fvm_gc_unpin(context, clip) == FVM_OK,
        "raw translation retains sign; clear and promote with rotationX = 0");
}

}


/* [GC:] EN: Keep both contexts until the allocation, GC and translation checks finish.
 * RU: Удерживать оба контекста до завершения проверок выделений, GC и переноса. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *foreign = 0;
    bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_context_create(runtime, &foreign) == FVM_OK;
    if (ok)
    {
        ok = exercise(context, foreign) && basis_exercise(context, foreign);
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
        std::puts("PASS spatial translation, signed scales, Euler angles, shear, identity, allocation rollback and GC");
    }
    return ok ? 0 : 1;
}

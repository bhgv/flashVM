/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise the shared shape-hit C ABI in a native mixed display tree.
 * RU: Проверить общий C ABI попадания в форму в нативном смешанном дереве.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include <cstdio>
#include <cmath>
#include <limits>

namespace
{


/* EN: Identify a failed contract. / RU: Назвать нарушенный контракт. */
bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "scene3d hit: %s\n", description);
    }
    return good;
}


/* [GC:] EN: Invoke a native drawing method using numeric arguments.
 * RU: Вызвать нативный метод рисования с числовыми аргументами. */
bool draw(FVM_Context *context, FVM_Object *clip, const char *method, unsigned int count,
          double x = 0, double y = 0)
{
    FVM_Value args[2], out;
    fvm_value_number(args, x);
    fvm_value_number(args + 1, y);
    return fvm_object_call(context, clip, method, count, args, &out) == FVM_OK;
}


/* [GC:] EN: Fill the local 100-pixel square and close it explicitly.
 * RU: Залить локальный квадрат 100 пикселей и явно замкнуть его. */
bool fill(FVM_Context *context, FVM_Object *clip)
{
    return draw(context, clip, "beginFill", 1, 0x224466) &&
        draw(context, clip, "moveTo", 2, 0, 0) &&
        draw(context, clip, "lineTo", 2, 100, 0) &&
        draw(context, clip, "lineTo", 2, 100, 100) &&
        draw(context, clip, "lineTo", 2, 0, 100) &&
        draw(context, clip, "lineTo", 2, 0, 0) &&
        draw(context, clip, "endFill", 0);
}


/* [GC:] EN: Create a physical child through the standard native method.
 * RU: Создать физического потомка стандартным нативным методом. */
FVM_Object *child(FVM_Context *context, FVM_Object *parent)
{
    FVM_Value args[2], out;
    if (fvm_value_string(args, "panel") != FVM_OK)
    {
        return 0;
    }
    fvm_value_number(args + 1, 1);
    return fvm_object_call(context, parent, "createEmptyMovieClip", 2, args, &out) == FVM_OK &&
        out.type == FVM_VALUE_OBJECT ? out.object : 0;
}


/* EN: Verify complete publication of a hit or miss.
 * RU: Проверить полную публикацию попадания или промаха. */
bool hit(FVM_Context *context, FVM_Object *clip, double x, double y, int expected)
{
    int found = -1;
    return fvm_scene3d_clip_hit_shape(context, clip, x, y, &found) == FVM_OK && found == expected;
}


/* [GC:] EN: Check projected descendants, original affine result, hidden geometry,
 * owner isolation and result preservation.
 * RU: Проверить пространственных потомков, прежний affine-результат,
 * скрытую геометрию, изоляцию контекста и сохранение результата. */
bool exercise(FVM_Context *context, FVM_Context *foreign)
{
    FVM_Object *root = 0;
    if (!check(fvm_standard_install(context) == FVM_OK &&
        fvm_movieclip_create(context, "root", 1, &root) == FVM_OK &&
        fvm_gc_pin(context, root) == FVM_OK, "native root"))
    {
        return false;
    }
    FVM_Object *panel = child(context, root);
    const FVM_Affine position = {1, 0, 0, 1, 220, 270};
    const FVM_Scene3DProjection camera = {90, 100, 150};
    if (!check(panel && fvm_gc_pin(context, panel) == FVM_OK &&
        fvm_movieclip_set_matrix(context, panel, &position) == FVM_OK &&
        fill(context, panel) &&
        fvm_scene3d_clip_set_projection(context, root, &camera) == FVM_OK &&
        hit(context, panel, 240, 300, 1) && hit(context, root, 180, 230, 0),
        "flat geometry before pose"))
    {
        return false;
    }
    if (!check(fvm_scene3d_clip_set_translation(context, root, FVM_SCENE3D_AXIS_Z, 250) == FVM_OK &&
        hit(context, panel, 180, 230, 1) && hit(context, root, 180, 230, 1) &&
        hit(context, panel, 240, 300, 0) && hit(context, panel, 159, 230, 0) &&
        fvm_gc_collect(context, 0) == FVM_OK && hit(context, panel, 180, 230, 1),
        "projected fill and descendants after GC"))
    {
        return false;
    }
    int own = -1;
    double x = -1, y = -2;
    if (!check(fvm_scene3d_clip_hit_own_shape(context, root, 180, 230, &own) == FVM_OK && own == 0 &&
        fvm_scene3d_clip_hit_own_shape(context, panel, 180, 230, &own) == FVM_OK && own == 1 &&
        fvm_scene3d_clip_stage_to_local(context, panel, 180, 230, &x, &y) == FVM_OK &&
        std::fabs(x - 40) < 1e-6 && std::fabs(y - 40) < 1e-6 &&
        fvm_scene3d_clip_stage_to_local(foreign, panel, 180, 230, &x, &y) == FVM_INVALID_ARGUMENT &&
        std::fabs(x - 40) < 1e-6 && std::fabs(y - 40) < 1e-6 &&
        fvm_scene3d_clip_stage_to_local(context, panel, 180, 230, &x, &x) == FVM_INVALID_ARGUMENT,
        "own path vs subtree and local pointer C ABI"))
    {
        return false;
    }
    int out = 99;
    FVM_Scene3DMatrix pose;
    const double inf = std::numeric_limits<double>::infinity();
    if (!check(fvm_scene3d_clip_get_pose(context, panel, &pose) == FVM_NOT_FOUND &&
        fvm_scene3d_clip_hit_shape(foreign, panel, 180, 230, &out) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_hit_shape(context, panel, inf, 230, &out) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_hit_shape(context, panel, 180, 230, 0) == FVM_INVALID_ARGUMENT && out == 99 &&
        fvm_scene3d_clip_set_translation(context, root, FVM_SCENE3D_AXIS_Z, -250) == FVM_OK &&
        hit(context, panel, 180, 230, 0) &&
        fvm_scene3d_clip_stage_to_local(context, panel, 180, 230, &x, &y) == FVM_NOT_FOUND &&
        std::fabs(x - 40) < 1e-6 && std::fabs(y - 40) < 1e-6 &&
        fvm_scene3d_clip_set_transform(context, root, 0, 0) == FVM_OK &&
        hit(context, panel, 240, 300, 1) && hit(context, root, 180, 230, 0) &&
        fvm_scene3d_clip_stage_to_local(context, panel, 240, 300, &x, &y) == FVM_OK &&
        x == 20 && y == 30,
        "no promotion, hidden plane, invalid inputs, restored affine"))
    {
        return false;
    }
    return fvm_gc_unpin(context, panel) == FVM_OK && fvm_gc_unpin(context, root) == FVM_OK;
}
}


/* [GC:] EN: Run in two contexts, release owned state on every path.
 * RU: Выполнить в двух контекстах, освободить состояние на любом пути. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *foreign = 0;
    bool ok = fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_create(runtime, &foreign) == FVM_OK;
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
    return ok ? 0 : 1;
}

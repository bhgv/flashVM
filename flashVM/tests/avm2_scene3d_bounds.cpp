/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise the shared projected Stage bounds C ABI in a native mixed display tree.
 * RU: Проверить общий C ABI границ сцены в нативном смешанном дереве.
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
        std::fprintf(stderr, "scene3d bounds: %s\n", description);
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


/* EN: Compare independent finite reference coordinates.
 * RU: Сравнить независимые конечные эталонные координаты. */
bool near(double first, double second)
{
    return std::fabs(first - second) < 1e-6;
}


/* [GC:] EN: Compare each stage edge with an independent rectangle.
 * RU: Сравнить каждый край сцены с независимым прямоугольником. */
bool bounds(FVM_Context *context, FVM_Object *clip, double x1, double y1, double x2, double y2,
            int expected = 1)
{
    FVM_PathBounds out = {-1, -2, -3, -4};
    int any = -1;
    return fvm_scene3d_clip_stage_bounds(context, clip, 1, &out, &any) == FVM_OK &&
        any == expected && near(out.x_min, x1) && near(out.y_min, y1) &&
        near(out.x_max, x2) && near(out.y_max, y2);
}


/* [GC:] EN: Verify separate local envelopes in a mixed tree, restoration,
 * hidden/crossing bounds and failure-atomic output.
 * RU: Проверить отдельные локальные границы смешанного дерева, возврат к 2D,
 * скрытие/пересечение глаза и атомарность выхода при отказе. */
bool exercise(FVM_Context *context, FVM_Context *foreign)
{
    FVM_Object *root = 0;
    if (!check(fvm_standard_install(context) == FVM_OK &&
        fvm_movieclip_create(context, "root", 1, &root) == FVM_OK &&
        fvm_gc_pin(context, root) == FVM_OK && fill(context, root), "flat root"))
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
        bounds(context, panel, 220, 270, 320, 370) &&
        bounds(context, root, 0, 0, 320, 370), "original affine tree"))
    {
        return false;
    }
    if (!check(fvm_scene3d_clip_set_translation(context, panel, FVM_SCENE3D_AXIS_Z, 250) == FVM_OK &&
        bounds(context, panel, 160, 210, 210, 260) &&
        bounds(context, root, 0, 0, 210, 260) &&
        fvm_gc_collect(context, 0) == FVM_OK && bounds(context, panel, 160, 210, 210, 260),
        "projected child independently of flat parent"))
    {
        return false;
    }
    if (!check(fvm_scene3d_clip_set_translation(context, panel, FVM_SCENE3D_AXIS_Z, -300) == FVM_OK &&
        bounds(context, panel, 0, 0, 0, 0, 0) &&
        bounds(context, root, 0, 0, 100, 100), "hidden child excluded from union"))
    {
        return false;
    }
    FVM_Scene3DMatrix crossing;
    if (!check(fvm_scene3d_from_affine(&position, &crossing) == FVM_OK, "build crossing matrix"))
    {
        return false;
    }
    crossing.values[2] = 1;
    crossing.values[14] = -300;
    FVM_PathBounds out = {1, 2, 3, 4};
    int any = 99;
    if (!check(fvm_scene3d_clip_set_transform(context, panel, 0, &crossing) == FVM_OK &&
        fvm_scene3d_clip_stage_bounds(context, panel, 1, &out, &any) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_stage_bounds(context, root, 1, &out, &any) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_stage_bounds(foreign, panel, 1, &out, &any) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_stage_bounds(context, panel, 2, &out, &any) == FVM_INVALID_ARGUMENT &&
        out.x_min == 1 && out.y_min == 2 && out.x_max == 3 && out.y_max == 4 && any == 99 &&
        fvm_scene3d_clip_set_transform(context, panel, &position, 0) == FVM_OK &&
        bounds(context, panel, 220, 270, 320, 370), "crossing/invalid errors and restored affine"))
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

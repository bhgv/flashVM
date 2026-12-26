/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify clip projection snapshots, analytic coordinates and the flat gate.
 * RU: Проверить снимки проекции, аналитические координаты и сохранение 2D-пути.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/gc.h"
#include "flashvm/property.h"
#include "../src/core/runtime.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/standard/movieclip_viewport.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{


/* EN: Identify one failed invariant. / RU: Назвать нарушенный инвариант. */
bool check(bool value, const char *description)
{
    if (!value)
    {
        std::fprintf(stderr, "scene3d points: %s\n", description);
    }
    return value;
}


/* EN: Compare independent analytic coordinates. / RU: Сравнить аналитические координаты. */
bool near(double actual, double expected)
{
    return std::fabs(actual - expected) < 1e-6;
}


/* [GC:] EN: Create an ordinary native child under a live parent.
 * RU: Создать обычного нативного потомка живого родителя. */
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


/* [GC:] EN: Count affine reads, not calls to projection-only storage probes.
 * RU: Считать чтения affine, а не обращения к закрытым данным проекции. */
FVM_Result read_x(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *,
                  FVM_Value *out, void *userdata)
{
    ++*static_cast<int *>(userdata);
    fvm_value_number(out, 220);
    return FVM_OK;
}


/* [GC:] EN: Verify numeric query and ownership across a mixed scene tree.
 * RU: Проверить числовой запрос и владение в смешанном дереве сцены. */
bool exercise(FVM_Context *context, FVM_Context *foreign)
{
    FVM_Object *root = 0;
    if (!check(fvm_standard_install(context) == FVM_OK &&
        fvm_movieclip_create(context, "root", 1, &root) == FVM_OK &&
        fvm_gc_pin(context, root) == FVM_OK, "create root"))
    {
        return false;
    }
    FVM_Object *panel = child(context, root);
    if (!check(panel && fvm_gc_pin(context, panel) == FVM_OK, "create panel"))
    {
        return false;
    }
    const FVM_Affine position = {1, 0, 0, 1, 220, 270};
    const FVM_Scene3DProjection root_camera = {90, 100, 150};
    const FVM_Scene3DProjection child_camera = {90, 200, 300};
    FVM_Scene3DMatrix world;
    FVM_Scene3DCamera camera = {11, 12, 13};
    std::memset(&world, 0, sizeof(world));
    const FVM_Scene3DMatrix sentinel = world;
    int getter_calls = 0, deleted = 0;
    if (!check(fvm_movieclip_set_matrix(context, panel, &position) == FVM_OK &&
        fvm_scene3d_clip_set_projection(context, root, &root_camera) == FVM_OK &&
        fvm_object_delete(context, panel, "_x", &deleted) == FVM_OK && deleted &&
        fvm_object_define_accessor_rooted(context, panel, "_x", read_x, 0, &getter_calls, root) == FVM_OK &&
        fvm_scene3d_clip_projection_state(context, panel, 1, &world, &camera) == FVM_NOT_FOUND &&
        getter_calls == 0 && std::memcmp(&world, &sentinel, sizeof(world)) == 0 &&
        camera.x == 11 && camera.y == 12 && camera.focal == 13,
        "flat gate never reads callback-backed affine"))
    {
        return false;
    }
    if (!check(fvm_scene3d_clip_set_translation(context, root, FVM_SCENE3D_AXIS_Z, 250) == FVM_OK &&
        fvm_scene3d_clip_projection_state(context, panel, 1, &world, &camera) == FVM_OK &&
        getter_calls == 1 && near(camera.focal, 250) && camera.x == 100 && camera.y == 150,
        "spatial ancestor and nearest camera in single query"))
    {
        return false;
    }
    double x = 0, y = 0, lx = 0, ly = 0;
    if (!check(fvm_scene3d_project(&world, &camera, 40, -20, 0, &x, &y) == FVM_OK &&
        near(x, 180) && near(y, 200) &&
        fvm_scene3d_unproject(&world, &camera, x, y, &lx, &ly) == FVM_OK &&
        near(lx, 40) && near(ly, -20) &&
        fvm_scene3d_project(&world, &camera, 0, 0, 250, &x, &y) == FVM_OK &&
        near(x, 140) && near(y, 190),
        "analytic point, depth and inverse"))
    {
        return false;
    }
    if (!check(fvm_scene3d_clip_set_projection(context, panel, &child_camera) == FVM_OK &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_scene3d_clip_projection_state(context, panel, 1, &world, &camera) == FVM_OK &&
        camera.x == 200 && camera.y == 300 &&
        fvm_scene3d_project(&world, &camera, 0, 0, 0, &x, &y) == FVM_OK &&
        near(x, 210) && near(y, 285),
        "local camera overrides ancestor after GC"))
    {
        return false;
    }

    /* EN: Structural errors cannot overwrite any numeric snapshot.
     * RU: Структурные ошибки не должны менять числовой снимок. */
    const FVM_Scene3DMatrix previous = world;
    const FVM_Scene3DCamera saved = camera;
    FVM_Object *data = 0;
    if (!check(fvm_movieclip_storage::state(root, data) == FVM_OK, "private root state"))
    {
        return false;
    }
    const FVM_Value parent = data->properties["parent"];
    data->properties["parent"] = fvm_movieclip_storage::object(root);
    const FVM_Result cycle = fvm_scene3d_clip_projection_state(context, panel, 1, &world, &camera);
    data->properties["parent"] = parent;
    if (!check(cycle == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_projection_state(foreign, panel, 1, &world, &camera) == FVM_INVALID_ARGUMENT &&
        fvm_scene3d_clip_projection_state(context, panel, 2, &world, &camera) == FVM_INVALID_ARGUMENT &&
        std::memcmp(&world, &previous, sizeof(world)) == 0 &&
        camera.x == saved.x && camera.y == saved.y && camera.focal == saved.focal,
        "cycle, wrong context and invalid selector preserve outputs"))
    {
        return false;
    }

    FVM_Value removed;
    if (!check(fvm_scene3d_clip_set_projection(context, panel, 0) == FVM_OK &&
        fvm_object_call(context, panel, "removeMovieClip", 0, 0, &removed) == FVM_OK &&
        fvm_scene3d_clip_projection_state(context, panel, 1, &world, &camera) == FVM_NOT_FOUND &&
        fvm_scene3d_clip_projection_state(context, panel, 0, &world, &camera) == FVM_OK &&
        camera.x == 250 && camera.y == 250 && near(world.values[12], 220) && near(world.values[14], 0) &&
        fvm_scene3d_clip_get_pose(context, panel, &world) == FVM_NOT_FOUND,
        "detached default camera without promotion"))
    {
        return false;
    }
    return fvm_gc_unpin(context, panel) == FVM_OK && fvm_gc_unpin(context, root) == FVM_OK;
}
}


/* [GC:] EN: Run native cases in two contexts and clean up.
 * RU: Выполнить нативные тесты в двух контекстах и освободить их. */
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
    if (ok)
    {
        std::puts("PASS projected points, inverse, camera inheritance, flat gate and callback count");
    }
    return ok ? 0 : 1;
}

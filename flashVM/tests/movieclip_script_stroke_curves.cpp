/* Copyright (c) 2027 bhgv
 * EN: Check curve coverage, retained geometry and serialized MovieClip strokes.
 * RU: Проверить покрытие кривых, сохранение геометрии и сериализацию штрихов MovieClip.
 */
#include <stdio.h>
#include <stdlib.h>
#include "script_stroke_fixture.hpp"
#include "flashvm/graphics_path.h"
#include "flashvm/serialization.h"
#include "../src/standard/movieclip_state.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/standard/movieclip_path_hull.hpp"
#include "../src/core/native_call_guard.hpp"


/* EN: Report a failed admission regression. / RU: Сообщить о сбое отсечения. */
static void check_hull(bool ok, const char *description)
{
    if (!ok)
    {
        fprintf(stderr, "%s\n", description);
        exit(EXIT_FAILURE);
    }
}


/* EN: Query the same own paint as the native pointer picker under its owner guard.
 * RU: Проверить собственную краску тем же способом, что нативный указатель, под барьером владельца. */
static bool own_hit(FVM_Context *context, FVM_Object *clip, double x, double y)
{
    FVM_NativeCallGuard guard(context);
    bool inside = false;
    check_hull(fvm_movieclip_own_shape_hit(context, clip, x, y, inside, true) == FVM_OK, "query own paint");
    return inside;
}


/* EN: Exercise an implicit starting point, an append beyond the old hull, a reflected
 * affine and square cap coverage beyond the raw bounds. Clear replaces the geometry.
 * RU: Проверить неявное начало, дописывание за старые границы, отражение и вылет
 * квадратного торца за прямоугольник оси. Clear заменяет геометрию. */
static void check_hit_hull(FVM_Context *context)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *clip = 0;
    check_hull(fvm_movieclip_create(context, "hull", 1, &clip) == FVM_OK && fvm_gc_pin(context, clip) == FVM_OK,
        "create pinned paint fixture");
    ss_xy(context, clip, "moveTo", -15, 8);
    ss_style(context, clip, 2, 0);
    ss_xy(context, clip, "lineTo", 7, 8);
    FVM_Object *data = 0, *paint = 0, *commands = 0;
    check_hull(state(clip, data) == FVM_OK && private_object(data, "active", paint) == FVM_OK &&
        private_object(paint, "commands", commands) == FVM_OK, "borrow the native command table");
    const fvm_movieclip_path::Hull *hull = fvm_movieclip_path::retained_hull(*commands);
    check_hull(hull && hull->box.x_min == -15 && hull->box.x_max == 7, "include the implicit Move in the hull");
    check_hull(own_hit(context, clip, -16.9, 8.5) && !own_hit(context, clip, 23, 8.25),
        "include the square cap and cull the remote point");
    const FVM_Path *local = fvm_movieclip_path::local_path(*commands);
    check_hull(local && fvm_path_count(local) == 2, "keep native scalars for a second query");
    ss_xy(context, clip, "lineTo", 22, 8);
    check_hull(!fvm_movieclip_path::local_path(*commands), "append discards the old command stream");
    check_hull(hull->box.x_max == 22 && own_hit(context, clip, 23, 8.25), "append extends the previous hull");
    local = fvm_movieclip_path::local_path(*commands);
    check_hull(local && fvm_path_count(local) == 3, "decode the complete extended stream");
    const FVM_Affine reflected = {-2, .5, 0, 1, 200, 30};
    check_hull(fvm_movieclip_set_matrix(context, clip, &reflected) == FVM_OK && own_hit(context, clip, 158, 48.5) &&
        !own_hit(context, clip, 138, 48.5), "evaluate the hull after reflection, skew and translation");
    check_hull(local == fvm_movieclip_path::local_path(*commands), "reuse local commands after a matrix change");
    const fvm_movieclip_path::Hull before = *hull;
    fvm_movieclip_path::restore_hull(*commands, before);
    check_hull(!fvm_movieclip_path::local_path(*commands) && own_hit(context, clip, 158, 48.5),
        "rollback discards derived commands and restores query results");
    const FVM_Affine too_far = {1, 0, 0, 1, 999999, 0};
    check_hull(fvm_movieclip_set_matrix(context, clip, &too_far) == FVM_OK, "position the clip near the native coordinate limit");
    {
        FVM_NativeCallGuard guard(context);
        bool inside = false;
        check_hull(fvm_movieclip_own_shape_hit(context, clip, 0, 0, inside, true) == FVM_INVALID_ARGUMENT,
            "a far query still validates unrepresentable transformed geometry");
    }
    FVM_Value value;
    check_hull(fvm_object_call(context, clip, "clear", 0, 0, &value) == FVM_OK && !own_hit(context, clip, 158, 48.5),
        "clear removes previously bounded paint");
    check_hull(fvm_gc_unpin(context, clip) == FVM_OK, "unpin paint fixture");
}


/* EN: Compare the direct native decode to a graph restored without derived bounds.
 * RU: Сравнить прямую сборку нативного контура с восстановленным графом без производных границ. */
static void check_transferred_path(FVM_Context *context)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *clip = 0;
    FVM_Path *path = 0;
    check_hull(fvm_movieclip_create(context, "typed", 1, &clip) == FVM_OK && fvm_gc_pin(context, clip) == FVM_OK &&
        fvm_path_create(&path) == FVM_OK, "create typed path fixture");
    ss_style(context, clip, 2, 1);
    check_hull(hit_add(path, FVM_PATH_MOVE, 4, 6) == FVM_OK &&
        hit_add(path, FVM_PATH_CUBIC, 8, 24, 21, 19, 20, 6) == FVM_OK &&
        fvm_graphics_clip_append_path(context, clip, path, FVM_GRAPHICS_PATH_NONZERO) == FVM_OK,
        "publish a native cubic command stream");
    fvm_path_destroy(path);
    const FVM_Affine matrix = {-1.25, .125, .225, 1, 25, 4};
    check_hull(fvm_movieclip_set_matrix(context, clip, &matrix) == FVM_OK, "apply an affine to the typed path");
    FVM_Value source = object(clip), restored;
    unsigned char *bytes = 0;
    size_t size = 0;
    check_hull(fvm_value_serialize(context, &source, &bytes, &size) == FVM_OK &&
        fvm_value_deserialize(context, bytes, size, &restored) == FVM_OK &&
        fvm_gc_pin(context, restored.object) == FVM_OK, "restore the command graph independently of the envelope");
    fvm_serialized_free(bytes);
    const unsigned edge = 32;
    unsigned char native_pixels[edge * edge * 4] = {}, restored_pixels[edge * edge * 4] = {};
    FVM_RasterSurface native = {native_pixels, edge, edge, edge * 4};
    FVM_RasterSurface copy = {restored_pixels, edge, edge, edge * 4};
    const FVM_Result drawn = fvm_movieclip_render(context, clip, &native);
    const FVM_Result replayed = fvm_movieclip_render(context, restored.object, &copy);
    if (drawn != FVM_UNSUPPORTED || replayed != FVM_UNSUPPORTED)
    {
        check_hull(drawn == FVM_OK && replayed == FVM_OK && !memcmp(native_pixels, restored_pixels, sizeof(native_pixels)),
            "native and restored command streams paint identical RGBA pixels");
    }
    for (unsigned y = 0; y < edge; ++y)
    {
        for (unsigned x = 0; x < edge; ++x)
        {
            check_hull(own_hit(context, clip, x, y) == own_hit(context, restored.object, x, y),
                "match hits through native and restored command decoders");
        }
    }
    check_hull(fvm_gc_unpin(context, restored.object) == FVM_OK && fvm_gc_unpin(context, clip) == FVM_OK,
        "unpin both command graphs");
}


int main()
{
    FVM_Config cfg;
    FVM_Runtime *rt = 0;
    FVM_Context *c = 0;
    if (!(fvm_config_init(&cfg) == FVM_OK && fvm_runtime_create(&cfg, &rt) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    ss_context(rt, &c);
    check_hit_hull(c);
    check_transferred_path(c);
    for (unsigned geometry = 1; geometry < 3; ++geometry)
    {
        for (unsigned kind = 0; kind < 4; ++kind)
        {
            for (unsigned cap = 0; cap < 3; ++cap)
            {
                for (unsigned join = 0; join < 2; ++join)
                {
                    FVM_Object *clip = ss_clip(c, cap, join, kind, geometry);
                    ss_pixels(c, clip, cap, join, kind, geometry);
                }
            }
        }
    }
    fvm_context_destroy(c);
    fvm_runtime_destroy(rt);
    return 0;
}

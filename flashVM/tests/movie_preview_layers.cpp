/* Copyright (c) 2026 bhgv
 * EN: Check movie-preview layer reuse, stroke transparency, and painter order.
 * RU: Проверить переиспользование слоёв предпросмотра, прозрачность мазка и порядок рисования.
 */
#include "../src/core/runtime.hpp"
#include "../src/render/movie_preview_layers.hpp"
#include "../src/render/movie_raster_cache.hpp"
#include "../src/render/movie_raster_debug.hpp"
#include "flashvm/execution.h"
#include "flashvm/gc.h"
#include "flashvm/input.h"
#include "flashvm/standard.h"
#include "flashvm/execution_mode.h"
#include "monotonic_port.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
namespace
{
#define CHECK(result) do { if (!(result)) { std::fprintf(stderr, "movie_preview_layers:%d: %s\n", \
    __LINE__, #result); std::exit(EXIT_FAILURE); } } while (0) /* Report the failed contract. */
const unsigned width = 256;       /* Fixture viewport width. */
const unsigned height = 232;      /* Fixture viewport height. */
const unsigned blue = 0x1249ce;   /* Front brush pigment. */
const unsigned red = 0x933124;    /* Background visible through the brush hole. */
const unsigned gold = 0xe9aa16;   /* Small rectangle placed over the brush. */
const unsigned green = 0x22a451;  /* Replacement pigment after a Graphics edit. */
const FVM_Affine identity = {1, 0, 0, 1, 0, 0}; /* User-space viewport. */


/* EN: Call a drawing method with native numeric arguments; values are copied.
 * RU: Вызвать метод рисования с числовыми аргументами, которые копируются. */
void draw(FVM_Context *context, FVM_Object *clip, const char *method, unsigned count,
    double x = 0, double y = 0, double end_x = 0, double end_y = 0)
{
    FVM_Value args[4], out;
    fvm_value_number(args, x);
    fvm_value_number(args + 1, y);
    fvm_value_number(args + 2, end_x);
    fvm_value_number(args + 3, end_y);
    CHECK(fvm_object_call(context, clip, method, count, args, &out) == FVM_OK);
}


/* EN: Attach an empty clip at the specified depth, retained by its parent.
 * RU: Добавить пустой клип на заданной глубине. Родитель удерживает клип. */
FVM_Object *child(FVM_Context *context, FVM_Object *parent, const char *name, unsigned depth)
{
    FVM_Value args[2], out;
    fvm_value_string(args, name);
    fvm_value_number(args + 1, depth);
    CHECK(fvm_object_call(context, parent, "createEmptyMovieClip", 2, args, &out) == FVM_OK);
    CHECK(out.type == FVM_VALUE_OBJECT);
    return out.object;
}


/* EN: Give a clip a solid rectangular fill in the indicated local rectangle.
 * RU: Залить указанный локальный прямоугольник клипа сплошным цветом. */
void rectangle(FVM_Context *context, FVM_Object *clip, unsigned color,
    double x, double y, double w, double h)
{
    draw(context, clip, "beginFill", 1, color);
    draw(context, clip, "moveTo", 2, x, y);
    draw(context, clip, "lineTo", 2, x + w, y);
    draw(context, clip, "lineTo", 2, x + w, y + h);
    draw(context, clip, "lineTo", 2, x, y + h);
    draw(context, clip, "lineTo", 2, x, y);
    draw(context, clip, "endFill", 0);
}


/* EN: Draw a fitted brush-like elliptical contour, optionally reversing its winding.
 * RU: Нарисовать эллиптический контур мазка с заданным направлением обхода. */
void contour(FVM_Context *context, FVM_Object *clip, double rx, double ry, bool reversed)
{
    const unsigned segments = 160;
    const double step = (reversed ? -2 : 2) * std::acos(-1.0) / segments;
    const double control = 1 / std::cos(step / 2);
    draw(context, clip, "moveTo", 2, rx, 0);
    for (unsigned index = 0; index < segments; ++index)
    {
        const double middle = (index + 0.5) * step;
        const double end = (index + 1) * step;
        draw(context, clip, "curveTo", 4, rx * std::cos(middle) * control, ry * std::sin(middle) * control,
            rx * std::cos(end), ry * std::sin(end));
    }
}


/* EN: Compose one viewport with the same borrowed cache as the Test Movie worker.
 * RU: Собрать кадр с тем же заимствованным кэшем, что и поток Test Movie. */
void frame(FVM_Context *context, FVM_Object *root, FVM_RasterSurface &surface,
    FVM_PreviewLayers *layers, double now, bool debug = false)
{
    context->preview_layers = layers;
    if (layers)
    {
        fvm_preview_layers_begin(*layers, now);
    }
    std::memset(surface.pixels, 255, surface.stride * surface.height);
    if (debug)
    {
        FVM_MovieRaster *recording = 0;
        const FVM_RasterColor white = {255, 255, 255, 255};
        CHECK(fvm_movie_raster_capture_debug(context, root, &identity, surface.width, surface.height,
            white, &recording) == FVM_OK);
        CHECK(fvm_movie_raster_draw(recording, &surface) == FVM_OK);
        fvm_movie_raster_destroy(recording);
    }
    else
    {
        CHECK(fvm_movieclip_render_view(context, root, &surface, &identity) == FVM_OK);
    }
    context->preview_layers = 0;
}


/* EN: Get a pixel's visible RGB. / RU: Прочитать видимый RGB пикселя. */
unsigned pixel(const FVM_RasterSurface &surface, unsigned x, unsigned y)
{
    const unsigned char *p = surface.pixels + y * surface.stride + x * 4U;
    return (unsigned)p[0] << 16 | (unsigned)p[1] << 8 | p[2];
}


/* EN: Require exact bake counts; reuse counts may grow as children are added.
 * RU: Проверить точное число растеризаций и нижнюю границу повторных наложений. */
void counts(const FVM_PreviewLayers &layers, unsigned bakes, unsigned min_reuses)
{
    unsigned long actual_bakes, reuses;
    fvm_preview_layer_counts(layers, actual_bakes, reuses);
    CHECK(actual_bakes == bakes && reuses >= min_reuses);
}


/* EN: Check intermediate pixels, painter order and unchanged script-visible
 * targets in surface. Use one authored transform write after the initial capture.
 * RU: Проверить промежуточные пиксели, порядок слоёв и прежние значения скрипта.
 * Изменить трансформацию после захвата начальной позы. */
void motion(FVM_Context *context, FVM_RasterSurface &surface, bool debug)
{
    FVM_Object *root = 0;
    CHECK(fvm_movieclip_create(context, "motionScene", 2, &root) == FVM_OK && fvm_gc_pin(context, root) == FVM_OK);
    FVM_Object *art = child(context, root, "moving", 10);
    rectangle(context, art, blue, 0, 0, 60, 12);
    rectangle(context, child(context, root, "maskingForeground", 20), gold, 59, 39, 5, 5);
    FVM_PreviewLayers *layers = fvm_preview_layers_create(context->runtime->config.memory_limit_bytes);
    CHECK(layers);
    const FVM_RasterColor white = {255, 255, 255, 255};
    frame(context, root, surface, layers, 0, debug);
    CHECK(!fvm_preview_layers_finish(layers, white) && pixel(surface, 22, 6) == blue);
    FVM_Value value;
    fvm_value_number(&value, 50);
    CHECK(fvm_object_set(context, art, "_x", &value) == FVM_OK && fvm_object_set(context, art, "_y", &value) == FVM_OK);
    fvm_value_number(&value, 90);
    CHECK(fvm_object_set(context, art, "_rotation", &value) == FVM_OK);
    frame(context, root, surface, layers, 50, debug);
    CHECK(fvm_preview_layers_finish(layers, white) && pixel(surface, 44, 75) == blue);
    unsigned long bakes, reuses, after_bakes, after_reuses;
    fvm_preview_layer_counts(*layers, bakes, reuses);
    CHECK(fvm_preview_layers_sample(*layers, surface, 0.5) == FVM_OK);
    CHECK(pixel(surface, 42, 48) == blue && pixel(surface, 61, 41) == gold && pixel(surface, 44, 75) == 0xffffff);
    CHECK(fvm_preview_layers_sample(*layers, surface, 1) == FVM_OK && pixel(surface, 44, 75) == blue);
    fvm_preview_layer_counts(*layers, after_bakes, after_reuses);
    CHECK(bakes == after_bakes && reuses == after_reuses);
    CHECK(fvm_object_get(context, art, "_x", &value) == FVM_OK && value.number == 50);
    CHECK(fvm_object_get(context, art, "_rotation", &value) == FVM_OK && std::fabs(value.number - 90) < 1e-8);
    FVM_MovieClipPlaybackInfo playback;
    playback.struct_size = sizeof(playback);
    CHECK(fvm_movieclip_get_playback_info(context, root, &playback) == FVM_OK && playback.frame == 1);
    draw(context, art, "clear", 0);
    rectangle(context, art, green, 0, 0, 60, 12);
    frame(context, root, surface, layers, 100, debug);
    CHECK(!fvm_preview_layers_finish(layers, white) && fvm_preview_layers_sample(*layers, surface, 0.5) == FVM_NOT_FOUND);
    CHECK(pixel(surface, 44, 75) == green);
    fvm_preview_layers_destroy(layers);
    fvm_gc_unpin(context, root);
}


/* EN: Move and rotate the same brush inside the viewport through 48 distinct poses.
 * RU: Провести кисть через 48 разных положений с поворотом и переносом. */
double rotations(FVM_Context *context, FVM_Object *root, FVM_Object *brush,
    FVM_RasterSurface &surface, FVM_PreviewLayers *layers)
{
    double start, finish;
    CHECK(fvm_port_monotonic_ms(&start));
    for (unsigned index = 0; index < 48; ++index)
    {
        const double angle = 0.14 * index;
        const double cs = std::cos(angle), sn = std::sin(angle);
        const FVM_Affine pose = {cs, sn, -sn, cs, 132 + 0.4 * index, 116 - 0.3 * index};
        CHECK(fvm_movieclip_set_matrix(context, brush, &pose) == FVM_OK);
        frame(context, root, surface, layers, 16 * index);
    }
    CHECK(fvm_port_monotonic_ms(&finish));
    return finish - start;
}


/* EN: Move a nested drag target under a turned parent. Its child paints
 * retain a raster while their screen translation changes. Drop restores
 * ordinary rendering, and neither phase changes the authored cache flag.
 * RU: Перетащить вложенный клип под повёрнутым родителем. Рисунок дочернего
 * клипа остаётся в растре при экранном сдвиге. После отпускания отрисовка
 * снова обычная. Авторский флаг кэша сохраняется во всех фазах. */
void nested_drag(FVM_Context *context, FVM_RasterSurface &surface)
{
    FVM_Object *root = 0;
    CHECK(fvm_movieclip_create(context, "dragScene", 1, &root) == FVM_OK && fvm_gc_pin(context, root) == FVM_OK);
    rectangle(context, child(context, root, "back", 10), red, 0, 0, width, height);
    FVM_Object *parent = child(context, root, "parent", 20);
    FVM_Object *target = child(context, parent, "target", 10);
    FVM_Object *art = child(context, target, "art", 10);
    rectangle(context, art, blue, 0, 0, 16, 10);
    rectangle(context, child(context, root, "front", 30), gold, 59, 24, 7, 8);
    const FVM_Affine turned = {0, 1, -1, 0, 45, 20};
    CHECK(fvm_movieclip_set_matrix(context, parent, &turned) == FVM_OK);
    CHECK(fvm_input_set_pointer(context, 0, 0) == FVM_OK && fvm_exec_drag_begin(context, target, 0, 0) == FVM_OK);
    frame(context, root, surface, 0, 0);
    const unsigned long hits = fvm_raster_cache_hits(context->raster_cache);
    CHECK(context->raster_cache && pixel(surface, 40, 22) == blue);
    for (unsigned offset = 1; offset <= 20; ++offset)
    {
        CHECK(fvm_input_set_pointer(context, offset, 0) == FVM_OK && fvm_exec_drag_update(context) == FVM_OK);
        frame(context, root, surface, 0, offset);
        CHECK(pixel(surface, 40 + offset, 22) == blue);
    }
    CHECK(pixel(surface, 40, 22) == red && pixel(surface, 60, 26) == gold);
    CHECK(fvm_raster_cache_hits(context->raster_cache) == hits + 20);
    draw(context, art, "clear", 0);
    rectangle(context, art, green, 0, 0, 16, 10);
    frame(context, root, surface, 0, 21);
    CHECK(pixel(surface, 60, 22) == green && fvm_raster_cache_hits(context->raster_cache) == hits + 20);
    CHECK(fvm_exec_drag_end(context) == FVM_OK);
    FVM_Value preference;
    CHECK(fvm_object_get(context, target, "cacheAsBitmap", &preference) == FVM_OK &&
        preference.type == FVM_VALUE_BOOLEAN && !preference.boolean);
    frame(context, root, surface, 0, 22);
    CHECK(pixel(surface, 60, 22) == green && fvm_raster_cache_hits(context->raster_cache) == hits + 20);
    fvm_gc_unpin(context, root);
}


/* EN: Run the renderer checks under the requested guest execution policy.
 * RU: Выполнить проверки рендера с заданным режимом исполнения гостя. */
void run(FVM_ExecutionMode mode)
{
    FVM_Runtime *runtime;
    FVM_Config config;
    FVM_Context *context;
    FVM_Object *root;
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK);
    CHECK(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    CHECK(fvm_movieclip_create(context, "scene", 1, &root) == FVM_OK && fvm_gc_pin(context, root) == FVM_OK);
    FVM_Object *brush = child(context, root, "brush", 20);
    rectangle(context, child(context, root, "back", 10), red, 0, 0, width, height);
    rectangle(context, child(context, root, "front", 30), gold, 197, 110, 20, 14);
    draw(context, brush, "beginFill", 1, blue);
    contour(context, brush, 80, 52, false);
    contour(context, brush, 60, 35, true);
    draw(context, brush, "endFill", 0);

    unsigned char rgba[width * height * 4];
    FVM_RasterSurface surface = {rgba, width, height, width * 4};
    FVM_PreviewLayers *layers = fvm_preview_layers_create(config.memory_limit_bytes);
    CHECK(layers);
    const double vectors = rotations(context, root, brush, surface, 0);
    const double bitmaps = rotations(context, root, brush, surface, layers);
    counts(*layers, 3, 141);
    CHECK(pixel(surface, 151, 102) == red);

    const FVM_Affine posed = {0, 1, -1, 0, 132, 116};
    CHECK(fvm_movieclip_set_matrix(context, brush, &posed) == FVM_OK);
    frame(context, root, surface, layers, 900);
    CHECK(pixel(surface, 174, 116) == blue);
    CHECK(pixel(surface, 132, 116) == red && pixel(surface, 205, 116) == gold);
    counts(*layers, 3, 144);
    for (unsigned index = 0; index < 20; ++index)
    {
        const double left = (20 - index) * 0.05;
        const FVM_Affine scaled = {left, 0, (19 - index) * 0.009, left, 132, 116};
        CHECK(fvm_movieclip_set_matrix(context, brush, &scaled) == FVM_OK);
        frame(context, root, surface, layers, 1000 + index * 16);
        counts(*layers, 3, 147 + index * 3);
    }
    const unsigned reduced = pixel(surface, 135, 116);
    CHECK((reduced & 255) > (red & 255) + 32);
    frame(context, root, surface, layers, 1450);
    counts(*layers, 3, 207);
    frame(context, root, surface, layers, 1490);
    counts(*layers, 4, 209);
    frame(context, root, surface, layers, 1800);
    counts(*layers, 4, 212);
    const FVM_Affine translated = {0, 0.05, -0.05, 0, 138, 108};
    CHECK(fvm_movieclip_set_matrix(context, brush, &translated) == FVM_OK);
    frame(context, root, surface, layers, 2000);
    counts(*layers, 4, 215);

    const FVM_Affine reset = {1, 0, 0, 1, 132, 116};
    CHECK(fvm_movieclip_set_matrix(context, brush, &reset) == FVM_OK);
    draw(context, brush, "clear", 0);
    rectangle(context, brush, green, -80, -52, 160, 104);
    frame(context, root, surface, layers, 2020);
    CHECK(pixel(surface, 132, 116) == green && pixel(surface, 205, 116) == gold);
    counts(*layers, 5, 217);
    nested_drag(context, surface);
    motion(context, surface, false);
    motion(context, surface, true);
    std::printf("PASS %s: 48 poses, one brush bake; vectors %.2f ms, layers %.2f ms; "
        "5%% scale, delayed rebake, alpha, edits and order; drag reuse and detached motion\n",
        mode == FVM_EXECUTION_INTERPRETER ? "interpreter" : "JIT", vectors, bitmaps);
    fvm_preview_layers_destroy(layers);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
}
}
#endif


/* EN: Check the configured raster backend in both modes. Headless builds may omit it.
 * RU: Проверить настроенный растеризатор в обоих режимах. Сборка может исключить графику. */
int main()
{
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    run(FVM_EXECUTION_INTERPRETER);
    run(FVM_EXECUTION_JIT);
#endif
    return 0;
}

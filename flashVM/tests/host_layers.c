/* Copyright (c) 2026 bhgv
 * EN: Verify retained pixels, layer order, input and ordinary raster fallback.
 * RU: Проверить переиспользование пикселей, порядок, ввод и обычную отрисовку.
 */
#include "flashvm/host.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "flashvm/host_layers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "host_layers:%d: %s\n", \
    __LINE__, #condition); exit(EXIT_FAILURE); } } while (0) /* Report fixture failures without assert. */
#define STAGE_WIDTH 160U  /* Full fallback test surface width. */
#define STAGE_HEIGHT 90U /* Full fallback test surface height. */


/* EN: Set a numeric MovieClip property. / RU: Установить числовое поле MovieClip. */
static void number(FVM_Context *context, FVM_Object *clip, const char *name, double value)
{
    FVM_Value property;
    fvm_value_number(&property, value);
    CHECK(fvm_object_set(context, clip, name, &property) == FVM_OK);
}


/* EN: Draw one solid local rectangle. / RU: Нарисовать локальный сплошной прямоугольник. */
static void rectangle(FVM_Context *context, FVM_Object *clip, double width, double height, unsigned long rgb)
{
    const unsigned points[][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}, {0, 0}};
    FVM_Value args[2], out;
    unsigned i;
    fvm_value_number(args, (double)rgb);
    CHECK(fvm_object_call(context, clip, "beginFill", 1, args, &out) == FVM_OK);
    for (i = 0; i < sizeof(points) / sizeof(points[0]); ++i)
    {
        fvm_value_number(args, width * points[i][0]);
        fvm_value_number(args + 1, height * points[i][1]);
        CHECK(fvm_object_call(context, clip, i ? "lineTo" : "moveTo", 2, args, &out) == FVM_OK);
    }
    CHECK(fvm_object_call(context, clip, "endFill", 0, 0, &out) == FVM_OK);
}


/* [GC:] EN: Attach a clip retained by root, with a matching texture rectangle.
 * RU: Добавить удерживаемый root клип с прямоугольником по размеру текстуры. */
static FVM_Object *add(FVM_Context *context, FVM_Object *root, const char *name,
    unsigned depth, unsigned width, unsigned height, unsigned long rgb)
{
    FVM_Value args[2], out;
    fvm_value_string(args, name);
    fvm_value_number(args + 1, depth);
    CHECK(fvm_object_call(context, root, "createEmptyMovieClip", 2, args, &out) == FVM_OK);
    CHECK(out.type == FVM_VALUE_OBJECT);
    number(context, out.object, "hostLayerWidth", width);
    number(context, out.object, "hostLayerHeight", height);
    rectangle(context, out.object, width, height, rgb);
    return out.object;
}


/* EN: Hit a real vector shape using physical and logical event coordinates.
 * RU: Проверить попадание в реальный контур из физических и логических координат. */
static void zoom_hit(FVM_Context *context, FVM_Object *clip)
{
    const FVM_StageLayout layout = {8, 12, 1.5, 1.25, FVM_STAGE_EXACT_FIT, 1};
    const unsigned int widths[] = {320, 400, 480, 560};
    unsigned int i;
    for (i = 0; i < sizeof(widths) / sizeof(widths[0]); ++i)
    {
        const double ratio = widths[i] / 320.0;
        FVM_Affine transform;
        FVM_Value input[3], hit;
        unsigned int outside;
        CHECK(fvm_host_stage_transform(&layout, -2, 3, 320, 200, widths[i], widths[i]*5/8,
            &transform) == FVM_OK);
        for (outside = 0; outside < 2; ++outside)
        {
            double x, y;
            CHECK(fvm_host_pointer_to_world(&transform, (outside ? 59.0 : 26.0)*ratio, 20.75*ratio,
                &x, &y) == FVM_OK);
            fvm_value_number(input, x);
            fvm_value_number(input+1, y);
            fvm_value_boolean(input+2, 1);
            CHECK(fvm_object_call(context, clip, "hitTest", 3, input, &hit) == FVM_OK &&
                hit.type == FVM_VALUE_BOOLEAN && !!hit.boolean == !outside);
        }
    }
}


/* EN: Exercise the owner-thread update path; the context owns all VM objects.
 * RU: Проверить обновление в потоке владельца. Контекст владеет объектами VM. */
int main(void)
{
    FVM_Runtime *runtime;
    FVM_Config config;
    FVM_Context *context;
    FVM_Object *root, *window, *shelf;
    FVM_HostLayers *layers;
    FVM_HostLayer desktop, initial_window, current, boundary;
    FVM_Affine pose = {1.5, 0, 0, 1.25, 45, 28};
    FVM_Value input[3], hit;
    const unsigned char *center;
    double x, y;
    FVM_Result result;
    unsigned char pixels[STAGE_WIDTH * STAGE_HEIGHT * 4];
    FVM_RasterSurface full = {0, STAGE_WIDTH, STAGE_HEIGHT, STAGE_WIDTH * 4};
    full.pixels = pixels;
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK);
    CHECK(fvm_movieclip_create(context, "desktop", 1, &root) == FVM_OK && fvm_gc_pin(context, root) == FVM_OK);
    CHECK(fvm_host_layers_create(&layers) == FVM_OK);
    CHECK(fvm_host_layers_get(layers, 0, &desktop) == FVM_NOT_FOUND);
    window = add(context, root, "window", 30, 30, 20, 0xff0000UL);
    zoom_hit(context, window);
    add(context, root, "background", 0, STAGE_WIDTH, STAGE_HEIGHT, 0x0000ffUL);
    add(context, root, "left", 10, 12, STAGE_HEIGHT, 0x00ff00UL);
    shelf = add(context, root, "right", 20, 12, STAGE_HEIGHT, 0x00ff00UL);
    number(context, shelf, "_x", STAGE_WIDTH - 12);
    result = fvm_host_layers_update(layers, context, root);
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    CHECK(result == FVM_OK);
    CHECK(fvm_host_layers_get(layers, 0, &desktop) == FVM_OK && desktop.width == STAGE_WIDTH);
    CHECK(fvm_host_layers_get(layers, 3, &initial_window) == FVM_OK && initial_window.width == 30);
    CHECK(fvm_host_layers_get(layers, 4, &boundary) == FVM_NOT_FOUND);
    CHECK(fvm_movieclip_set_matrix(context, window, &pose) == FVM_OK);
    number(context, window, "hostLayerOpacity", 50);
    CHECK(fvm_host_layers_update(layers, context, root) == FVM_OK);
    CHECK(fvm_host_layers_get(layers, 0, &current) == FVM_OK && current.revision == desktop.revision &&
        current.pixels == desktop.pixels);
    CHECK(fvm_host_layers_get(layers, 3, &current) == FVM_OK && current.revision == initial_window.revision &&
        current.pixels == initial_window.pixels && current.opacity == 128 && current.world.xx == 1.5 &&
        current.world.yy == 1.25 && current.world.x0 == 45 && current.world.y0 == 28);
    CHECK(fvm_host_pointer_to_world(&current.world, 60, 33, &x, &y) == FVM_OK && x == 10 && y == 4);
    fvm_value_number(input, 60);
    fvm_value_number(input + 1, 33);
    fvm_value_boolean(input + 2, 1);
    CHECK(fvm_object_call(context, window, "hitTest", 3, input, &hit) == FVM_OK && hit.boolean);
    fvm_value_number(input, 20);
    CHECK(fvm_object_call(context, window, "hitTest", 3, input, &hit) == FVM_OK && !hit.boolean);

    rectangle(context, window, 30, 20, 0x00ff00UL);
    CHECK(fvm_host_layers_update(layers, context, root) == FVM_OK);
    CHECK(fvm_host_layers_get(layers, 3, &current) == FVM_OK && current.revision != initial_window.revision);
    center = current.pixels + 5 * current.stride + 5 * 4;
    CHECK(center[0] == 0 && center[1] == 255 && center[2] == 0 && center[3] == 255);
    CHECK(fvm_host_layers_get(layers, 0, &boundary) == FVM_OK && boundary.revision == desktop.revision);

    number(context, window, "hostLayerWidth", 20);
    CHECK(fvm_host_layers_update(layers, context, root) == FVM_UNSUPPORTED);
    CHECK(fvm_host_layers_get(layers, 3, &boundary) == FVM_OK && boundary.revision == current.revision);
    memset(pixels, 0, sizeof(pixels));
    CHECK(fvm_movieclip_render(context, root, &full) == FVM_OK);
    center = pixels + 40 * full.stride + 80 * 4;
    CHECK(center[0] == 0 && center[1] == 255 && center[2] == 0 && center[3] == 255);
    number(context, window, "hostLayerWidth", 30);

    fvm_value_undefined(input);
    input[0].type = FVM_VALUE_OBJECT;
    input[0].object = shelf;
    CHECK(fvm_object_call(context, window, "setMask", 1, input, &hit) == FVM_OK);
    CHECK(fvm_host_layers_update(layers, context, root) == FVM_UNSUPPORTED);
    CHECK(fvm_host_layers_get(layers, 3, &boundary) == FVM_OK && boundary.revision == current.revision);
#else
    (void)window;
    (void)initial_window;
    (void)current;
    (void)boundary;
    (void)pose;
    (void)input;
    (void)hit;
    (void)center;
    (void)x;
    (void)y;
    (void)full;
    CHECK(result == FVM_UNSUPPORTED);
#endif
    fvm_host_layers_destroy(layers);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return 0;
}

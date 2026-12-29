/* Copyright (c) 2026 bhgv
 * EN: Check the Stage namespace across SWF versions and exercise host layout and resize.
 * RU: Проверить пространство Stage для разных версий SWF, размещение и изменение размеров.
 */
#include "flashvm/flashvm.h"
#include "flashvm/gc.h"
#include "flashvm/host.h"
#include <math.h>
#include "flashvm/stage.h"
#include "flashvm/standard.h"
#include "flashvm/value.h"
#include <stdio.h>
#include <string.h>

/* Fail the current test case and report the unsuccessful condition. */
#define CHECK(condition)                                                                                              \
    do                                                                                                                \
    {                                                                                                                 \
        if (!(condition))                                                                                             \
        {                                                                                                             \
            fprintf(stderr, "Stage check at line %d: %s\n", __LINE__, #condition);                                     \
            return 0;                                                                                                 \
        }                                                                                                             \
    } while (0)

typedef struct ResizeState
{
    FVM_Object *stage; /* Borrowed namespace, rooted by the context global. */
    unsigned int calls; /* Count actual notifications. */
    double width; /* Expected width before delivery. */
    double height; /* Expected height before delivery. */
} ResizeState;


/* EN: Read a numeric property on the borrowed Stage object and compare its value.
 * RU: Прочитать числовое свойство Stage и сравнить его значение. */
static int number_is(FVM_Context *context, FVM_Object *stage, const char *name, double number)
{
    FVM_Value value;
    return fvm_object_get(context, stage, name, &value) == FVM_OK &&
        value.type == FVM_VALUE_NUMBER && value.number == number;
}


/* EN: Assign text to the borrowed Stage object. The context adopts it as needed.
 * RU: Присвоить текст свойству Stage. Контекст сохранит строку при необходимости. */
static FVM_Result set_text(FVM_Context *context, FVM_Object *stage, const char *name, const char *text)
{
    FVM_Value value;
    FVM_Result result = fvm_value_string(&value, text);
    return result == FVM_OK ? fvm_object_set(context, stage, name, &value) : result;
}


/* EN: Verify that the callback receives fresh dimensions and no synthetic arguments.
 * RU: Убедиться, что обработчик получает новые размеры и вызывается без аргументов. */
static FVM_Result on_resize(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *data)
{
    ResizeState *state = (ResizeState *)data;
    (void)self;
    (void)args;
    fvm_value_undefined(out);
    ++state->calls;
    if (count || !number_is(context, state->stage, "width", state->width) ||
        !number_is(context, state->stage, "height", state->height) ||
        fvm_stage_set_viewport(context, 1, 1) != FVM_INVALID_ARGUMENT)
    {
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN: Check logical events and rounded, independently scaled device pixels.
 * RU: Сверить события окна и независимо округлённые пиксели устройства. */
static int zoom(const FVM_StageLayout *layout)
{
    const unsigned int sizes[][2] = {{200, 200}, {250, 250}, {300, 300}, {351, 349}};
    const double u = layout->x + 71.25 * layout->scale_x;
    const double v = layout->y + 22.75 * layout->scale_y;
    unsigned int i;
    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i)
    {
        FVM_Affine transform;
        double x, y;
        CHECK(fvm_host_stage_transform(layout, -10.5, 6.25, 200, 200, sizes[i][0], sizes[i][1],
            &transform) == FVM_OK);
        CHECK(fvm_host_pointer_to_world(&transform, u * sizes[i][0] / 200, v * sizes[i][1] / 200,
            &x, &y) == FVM_OK && fabs(x - 60.75) < 1e-10 && fabs(y - 29) < 1e-10);
    }
    return 1;
}


/* EN: Check member visibility and the resize and rendering contract for an authored 100×50 frame.
 * RU: Проверить видимость членов, изменение размеров и вывод кадра 100×50. */
static int check_stage(FVM_Context *context, unsigned char version)
{
    unsigned char movie[] = {'F', 'W', 'S', 8, 23, 0, 0, 0, 103, 156, 56, 71, 206, 28, 32, 0, 12, 1, 0, 64, 0, 0, 0};
    FVM_Value stage_value, value, listener;
    FVM_Object *stage;
    FVM_StageLayout layout;
    ResizeState state;
    movie[3] = version;
    CHECK(fvm_load_memory(context, movie, sizeof(movie)) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    CHECK(fvm_get_global(context, "Stage", &stage_value) == FVM_OK);
    if (version < 5)
    {
        CHECK(stage_value.type == FVM_VALUE_UNDEFINED);
        return 1;
    }
    CHECK(stage_value.type == FVM_VALUE_OBJECT);
    stage = stage_value.object;
    CHECK(fvm_object_get(context, stage, "width", &value) == FVM_OK);
    if (version < 6)
    {
        CHECK(value.type == FVM_VALUE_UNDEFINED);
        return 1;
    }
    CHECK(value.type == FVM_VALUE_NUMBER && value.number == 100);
    CHECK(number_is(context, stage, "height", 50));
    fvm_value_number(&value, 1);
    (void)fvm_object_set(context, stage, "width", &value);
    CHECK(number_is(context, stage, "width", 100));
    CHECK(fvm_object_get(context, stage, "scaleMode", &value) == FVM_OK &&
        value.type == FVM_VALUE_STRING && strcmp(value.string, "showAll") == 0);
    CHECK(fvm_stage_get_layout(context, 100, 50, 200, 200, &layout) == FVM_OK &&
        layout.scale_x == 2 && layout.scale_y == 2 && layout.x == 0 && layout.y == 50 && layout.show_menu);
    CHECK(zoom(&layout));
    CHECK(set_text(context, stage, "scaleMode", "noBorder") == FVM_OK);
    CHECK(set_text(context, stage, "align", "BR") == FVM_OK);
    CHECK(fvm_stage_get_layout(context, 100, 50, 200, 200, &layout) == FVM_OK &&
        layout.scale_x == 4 && layout.scale_y == 4 && layout.x == -200 && layout.y == 0);
    CHECK(zoom(&layout));
    CHECK(set_text(context, stage, "scaleMode", "exactFit") == FVM_OK);
    CHECK(set_text(context, stage, "scaleMode", "unknown") == FVM_OK);
    CHECK(fvm_stage_get_layout(context, 100, 50, 200, 200, &layout) == FVM_OK &&
        layout.scale_x == 2 && layout.scale_y == 4 && layout.x == 0 && layout.y == 0);
    CHECK(zoom(&layout));
    CHECK(fvm_stage_set_viewport(context, 200, 200) == FVM_OK && number_is(context, stage, "width", 100));
    CHECK(set_text(context, stage, "scaleMode", "noScale") == FVM_OK);
    CHECK(set_text(context, stage, "align", "TL") == FVM_OK);
    CHECK(number_is(context, stage, "width", 200) && number_is(context, stage, "height", 200));
    fvm_value_boolean(&value, 0);
    CHECK(fvm_object_set(context, stage, "showMenu", &value) == FVM_OK);
    CHECK(fvm_stage_get_layout(context, 100, 50, 200, 200, &layout) == FVM_OK &&
        layout.scale_x == 1 && layout.scale_y == 1 && layout.x == 0 && layout.y == 0 && !layout.show_menu);
    CHECK(zoom(&layout));
    state.stage = stage;
    state.calls = 0;
    state.width = 300;
    state.height = 240;
    fvm_value_undefined(&listener);
    CHECK(fvm_object_create(context, &listener.object) == FVM_OK);
    listener.type = FVM_VALUE_OBJECT;
    CHECK(fvm_object_define_method_rooted(context, listener.object, "onResize", on_resize, &state, 0) == FVM_OK);
    CHECK(fvm_object_call(context, stage, "addListener", 1, &listener, &value) == FVM_OK);
    CHECK(fvm_object_call(context, stage, "addListener", 1, &listener, &value) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(fvm_stage_set_viewport(context, 300, 240) == FVM_OK && state.calls == 1);
    CHECK(fvm_stage_set_viewport(context, 300, 240) == FVM_OK && state.calls == 1);
    CHECK(set_text(context, stage, "scaleMode", "showAll") == FVM_OK);
    CHECK(fvm_stage_set_viewport(context, 320, 250) == FVM_OK && state.calls == 1);
    CHECK(fvm_object_call(context, stage, "removeListener", 1, &listener, &value) == FVM_OK &&
        value.type == FVM_VALUE_BOOLEAN && value.boolean);
    CHECK(set_text(context, stage, "scaleMode", "noScale") == FVM_OK);
    CHECK(fvm_stage_set_viewport(context, 340, 260) == FVM_OK && state.calls == 1);
    return 1;
}


/* EN: Create independent VM contexts for each SWF profile and release all test state.
 * RU: Создать отдельный контекст ВМ для каждой версии SWF и освободить ресурсы теста. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    unsigned char version;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    for (version = 4; version <= 8; ++version)
    {
        FVM_Context *context = 0;
        int passed = fvm_context_create(runtime, &context) == FVM_OK && check_stage(context, version);
        fvm_context_destroy(context);
        if (!passed)
        {
            fvm_runtime_destroy(runtime);
            fprintf(stderr, "Stage fixture failed for SWF%u\n", version);
            return 1;
        }
    }
    fvm_runtime_destroy(runtime);
    puts("PASS Stage SWF4–8, layout, resize listener and GC");
    return 0;
}

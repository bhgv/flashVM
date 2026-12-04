/* Copyright (c) 2026 bhgv
 * EN: Drive authored buttons and nine-slice sprites through real input and raster paths.
 * RU: Проверка авторских кнопок и Scale9 через ввод и растеризацию.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "../src/swf/button_constants.h"
#include "../src/render/movie_raster.h"
#include "flashvm/clip_actions.h"
#include "flashvm/execution.h"
#include "flashvm/input.h"
#include "flashvm/keyboard.h"
#include "flashvm/serialization.h"
#include "flashvm/swf.h"

namespace
{


/* EN: Stop at a failed scene invariant. / RU: Остановиться при нарушении свойства сцены. */
void expect(bool condition, const char *description)
{
    if (!condition)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Give the shared rectangle fixture a distinct opaque fill.
 * RU: Задать прямоугольнику из общего теста отдельный непрозрачный цвет. */
Bytes tile(unsigned id, unsigned channel)
{
    Bytes result = shape(id, 32);
    result[13] = channel == 0 ? 255 : 0;
    result[14] = channel == 1 ? 255 : 0;
    result[15] = channel == 2 ? 255 : 0;
    return result;
}


/* EN: Encode one button child, optionally including DefineButton2 color data.
 * RU: Закодировать элемент кнопки с цветом для DefineButton2. */
void child(Bytes &records, unsigned state, unsigned id, long shift, bool extended)
{
    records.push_back((unsigned char)state);
    u16(records, id);
    u16(records, 1);
    append(records, matrix(shift, 0));
    if (extended)
    {
        records.push_back(0);
    }
}


/* EN: Use a SWF4-compatible SetVariable action in the button's parent timeline.
 * RU: Использовать SetVariable из SWF4 в родительской шкале кнопки. */
Bytes set_seen(const char *value)
{
    Bytes result, payload;
    payload.push_back(0);
    text(payload, "seen");
    payload.push_back(0);
    text(payload, value);
    result.push_back(0x96);
    u16(result, (unsigned)payload.size());
    append(result, payload);
    result.push_back(0x1d);
    result.push_back(0);
    return result;
}


/* EN: Build either button tag with separate HitTest geometry and release bytecode.
 * RU: Собрать тег кнопки с отдельной геометрией HitTest и действием отпускания. */
Bytes button_film(bool extended, bool bad_offset = false, bool masked = false)
{
    Bytes records, record, tags, empty;
    child(records, FVM_SWF_BUTTON_UP, 1, 0, extended);
    child(records, FVM_SWF_BUTTON_OVER, 2, 0, extended);
    child(records, FVM_SWF_BUTTON_DOWN, 3, 0, extended);
    child(records, FVM_SWF_BUTTON_HIT, 1, 80, extended);
    records.push_back(0);
    u16(record, 4);
    if (extended)
    {
        record.push_back(0);
        u16(record, (unsigned)records.size() + (bad_offset ? 1 : 2));
    }
    append(record, records);
    const Bytes release = set_seen("17");
    if (extended)
    {
        u16(record, (unsigned)release.size() + 4);
        u16(record, FVM_SWF_BUTTON_RELEASE);
        append(record, release);
        u16(record, 0);
        u16(record, 'q' << FVM_SWF_BUTTON_KEY_SHIFT);
        append(record, set_seen("31"));
    }
    else
    {
        append(record, release);
    }
    tag(tags, 32, tile(1, 0));
    tag(tags, 32, tile(2, 1));
    tag(tags, 32, tile(3, 2));
    tag(tags, extended ? FVM_SWF_DEFINE_BUTTON2 : FVM_SWF_DEFINE_BUTTON, record);
    if (masked)
    {
        Bytes mask = place(70, 1, 1, 0, 0);
        u16(mask, 2);
        tag(tags, 26, mask);
    }
    tag(tags, 26, place(38, masked ? 2 : 1, 4, 0, 0, "button"));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes swf = movie(tags, 1);
    swf[3] = extended ? 8 : 4;
    return swf;
}


/* EN: Import a real timeline using the context's ordinary playback path.
 * RU: Импортировать шкалу через штатный путь воспроизведения контекста. */
FVM_Object *start(FVM_Context *context, const Bytes &swf)
{
    FVM_Object *root = 0;
    expect(fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK, "load SWF");
    expect(fvm_swf_root(context, &root) == FVM_OK && root, "import root");
    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "advance first frame");
    return root;
}


/* EN: Verify an interior pixel in both direct and detached raster paths.
 * RU: Сверить внутренний пиксель в обычной и независимой отрисовке. */
void pixel(FVM_Context *context, FVM_Object *root, unsigned x, unsigned y, unsigned ink)
{
    unsigned char rgba[104 * 104 * 4] = {0};
    FVM_RasterSurface surface = {rgba, 104, 104, 104 * 4};
    const FVM_Result rendered = fvm_movieclip_render(context, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (rendered == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    expect(rendered == FVM_OK, "render scene");
    const unsigned char *sample = rgba + (y * 104 + x) * 4;
    expect(sample[3] == 255 && sample[ink] == 255 && !sample[(ink + 1) % 3] && !sample[(ink + 2) % 3],
        "expected interior color");
    FVM_MovieRaster *recording = 0;
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor clear = {0, 0, 0, 0};
    expect(fvm_movie_raster_capture(context, root, &view, 104, 104, clear, &recording) == FVM_OK, "capture scene");
    unsigned char replayed[sizeof(rgba)] = {0};
    surface.pixels = replayed;
    const FVM_Result drawn = fvm_movie_raster_draw(recording, &surface);
    fvm_movie_raster_destroy(recording);
    expect(drawn == FVM_OK && !std::memcmp(rgba, replayed, sizeof(rgba)), "replay direct pixels");
}


/* EN: Publish a world pointer and dispatch its ordinary root input event.
 * RU: Установить мировые координаты и доставить обычное событие корня. */
void pointer(FVM_Context *context, FVM_Object *root, double x, unsigned long event)
{
    expect(fvm_input_set_pointer(context, x, 8) == FVM_OK, "set pointer");
    expect(fvm_movieclip_dispatch_input(context, root, event) == FVM_OK, "dispatch pointer");
}


/* EN: Confirm an authored Button exposes SWF8 display filters through its own prototype.
 * RU: Проверить доступ к фильтрам SWF8 через прототип кнопки, созданной из тега. */
void button_filters(FVM_Context *context, FVM_Object *button)
{
    FVM_Value filters, length, filter, copied;
    expect(fvm_object_get(context, button, "filters", &filters) == FVM_OK && filters.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, filters.object, "length", &length) == FVM_OK && length.number == 0,
        "authored Button starts with an empty Array");
    FVM_Object *glow = 0;
    expect(fvm_construct(context, "flash.filters.GlowFilter", 0, 0, &glow) == FVM_OK, "create Button glow");
    fvm_value_undefined(&filter);
    filter.type = FVM_VALUE_OBJECT;
    filter.object = glow;
    expect(fvm_object_set(context, filters.object, "0", &filter) == FVM_OK &&
        fvm_object_set(context, button, "filters", &filters) == FVM_OK &&
        fvm_object_get(context, button, "filters", &filters) == FVM_OK &&
        fvm_object_get(context, filters.object, "0", &copied) == FVM_OK &&
        copied.type == FVM_VALUE_OBJECT && copied.object != glow, "copy assigned Button filters");
    FVM_Object *empty = 0;
    expect(fvm_construct(context, "Array", 0, 0, &empty) == FVM_OK, "create empty filter list");
    filters.object = empty;
    expect(fvm_object_set(context, button, "filters", &filters) == FVM_OK, "remove Button filters");
}


/* EN: Check hover, press, outside release and parent-scope authored actions.
 * RU: Проверить наведение, нажатие, отпускание вне кнопки и область действий. */
void verify_button(FVM_Context *context, bool extended)
{
    FVM_Object *root = start(context, button_film(extended));
    FVM_Value button_class;
    expect(fvm_get_global(context, "Button", &button_class) == FVM_OK, "read versioned Button class");
    if (extended)
    {
        FVM_Value button, type, value, movieclip_class;
        expect(button_class.type == FVM_VALUE_OBJECT &&
            fvm_object_get(context, root, "button", &button) == FVM_OK && button.type == FVM_VALUE_OBJECT,
            "expose authored Button");
        expect(fvm_exec_instance_of(context, &button, &button_class, &value) == FVM_OK &&
            value.type == FVM_VALUE_BOOLEAN && value.boolean, "authored Button instanceof Button");
        expect(fvm_get_global(context, "MovieClip", &movieclip_class) == FVM_OK &&
            fvm_exec_instance_of(context, &button, &movieclip_class, &value) == FVM_OK &&
            value.type == FVM_VALUE_BOOLEAN && !value.boolean, "Button has a distinct prototype");
        expect(fvm_exec_type_of(context, &button, &type) == FVM_OK &&
            type.type == FVM_VALUE_STRING && !std::strcmp(type.string, "object"), "Button typeof");
        expect(fvm_object_call(context, button.object, "getDepth", 0, 0, &value) == FVM_OK &&
            value.type == FVM_VALUE_NUMBER, "Button depth");
        expect(fvm_object_get(context, button.object, "_parent", &value) == FVM_OK &&
            value.type == FVM_VALUE_OBJECT && value.object == root, "Button parent");
        button_filters(context, button.object);
    }
    else
    {
        expect(button_class.type == FVM_VALUE_UNDEFINED, "SWF4 hides the Button class");
    }
    pixel(context, root, 8, 8, 0);
    pointer(context, root, 18, FVM_CLIP_EVENT_MOUSE_MOVE);
    pixel(context, root, 8, 8, 1);
    pointer(context, root, 18, FVM_CLIP_EVENT_MOUSE_DOWN);
    pixel(context, root, 8, 8, 2);
    pointer(context, root, 22, FVM_CLIP_EVENT_MOUSE_MOVE);
    pixel(context, root, 8, 8, 0);
    pointer(context, root, 22, FVM_CLIP_EVENT_MOUSE_UP);
    FVM_Value seen;
    expect(fvm_object_get(context, root, "seen", &seen) == FVM_OK && seen.type == FVM_VALUE_UNDEFINED,
        "outside release skips the inside action");
    pointer(context, root, 18, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, root, 18, FVM_CLIP_EVENT_MOUSE_UP);
    expect(fvm_object_get(context, root, "seen", &seen) == FVM_OK && seen.type == FVM_VALUE_STRING && !std::strcmp(seen.string, "17"),
        "run the release block in the containing timeline");
    if (extended)
    {
        expect(fvm_movieclip_dispatch_key_press(context, root, 'q') == FVM_OK, "deliver button KeyPress");
        expect(fvm_object_get(context, root, "seen", &seen) == FVM_OK && seen.type == FVM_VALUE_STRING && !std::strcmp(seen.string, "31"), "run the matching key block");
        Bytes bad = button_film(true, true);
        expect(fvm_movieclip_load_swf(context, bad.begin(), bad.size(), "bad", &root) == FVM_INVALID_ARGUMENT && !root,
            "reject a malformed ActionOffset");
    }
}


/* EN: Set a button record's RGB additive terms in signed nine-bit fields.
 * RU: Записать цветовые смещения элемента кнопки знаковыми девятибитными полями. */
void rgb_offset(Bytes &tag_body, long red, long green, long blue)
{
    Bits transform;
    transform.put(1, 1);
    transform.put(0, 1);
    transform.put(9, 4);
    transform.put(red, 9);
    transform.put(green, 9);
    transform.put(blue, 9);
    append(tag_body, transform.b);
}


/* EN: Encode one SetTabIndex tag for an instance at depth. / RU: Записать индекс Tab для глубины depth. */
void tab_index(Bytes &tags, unsigned depth, unsigned index)
{
    Bytes control;
    u16(control, depth);
    u16(control, index);
    tag(tags, 66, control);
}


/* EN: Drive legacy color transforms and Tab across authored controls and a seek.
 * RU: Сверить цвет обычной кнопки и порядок Tab до и после перехода по кадрам. */
void verify_legacy_color_and_tab(FVM_Context *context)
{
    Bytes tags, record, colors, empty;
    tag(tags, 32, tile(1, 0));
    u16(record, 2);
    child(record, FVM_SWF_BUTTON_UP | FVM_SWF_BUTTON_HIT, 1, 0, false);
    child(record, FVM_SWF_BUTTON_OVER | FVM_SWF_BUTTON_DOWN, 1, 0, false);
    record.push_back(0);
    record.push_back(0);
    tag(tags, FVM_SWF_DEFINE_BUTTON, record);
    u16(colors, 2);
    rgb_offset(colors, -255, 255, 0);
    rgb_offset(colors, -255, 0, 255);
    tag(tags, 23, colors);
    tag(tags, 26, place(38, 1, 2, 0, 0, "first"));
    tag(tags, 26, place(38, 2, 2, 640, 0, "second"));
    tag(tags, 26, place(38, 3, 2, 1280, 0, "third"));
    tab_index(tags, 1, 20);
    tab_index(tags, 2, 10);
    tab_index(tags, 3, 30);
    tab_index(tags, 4, 0);
    tag(tags, 1, empty);
    tab_index(tags, 1, 5);
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    FVM_Object *root = start(context, movie(tags, 2));
    pixel(context, root, 8, 8, 1);
    pointer(context, root, 8, FVM_CLIP_EVENT_MOUSE_MOVE);
    pixel(context, root, 8, 8, 2);

    FVM_Value first, second, value;
    FVM_Object *focus = 0;
    expect(fvm_object_get(context, root, "first", &first) == FVM_OK && first.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, root, "second", &second) == FVM_OK && second.type == FVM_VALUE_OBJECT,
        "expose both named buttons");
    expect(fvm_object_get(context, first.object, "tabIndex", &value) == FVM_OK && value.number == 20,
        "read the first frame's tabIndex");
    expect(fvm_movieclip_dispatch_key_press(context, root, FVM_CLIP_KEY_TAB) == FVM_OK &&
        fvm_input_get_keyboard_focus(context, &focus) == FVM_OK && focus == second.object, "Tab uses index order");
    expect(fvm_movieclip_dispatch_key_press(context, root, FVM_CLIP_KEY_TAB) == FVM_OK &&
        fvm_input_get_keyboard_focus(context, &focus) == FVM_OK && focus == first.object, "Tab advances focus");
    FVM_KeyboardState keyboard;
    keyboard.struct_size = sizeof(keyboard);
    expect(fvm_input_get_keyboard(context, &keyboard) == FVM_OK, "read keyboard state");
    keyboard.down[FVM_KEY_SHIFT] = 1;
    expect(fvm_input_set_keyboard(context, &keyboard) == FVM_OK &&
        fvm_movieclip_dispatch_key_press(context, root, FVM_CLIP_KEY_TAB) == FVM_OK &&
        fvm_input_get_keyboard_focus(context, &focus) == FVM_OK && focus == second.object &&
        fvm_input_reset_keyboard(context) == FVM_OK, "Shift+Tab reverses traversal");
    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK &&
        fvm_object_get(context, first.object, "tabIndex", &value) == FVM_OK && value.number == 5,
        "apply the next frame's tab index");
    fvm_value_number(&value, 1);
    FVM_Value ignored;
    expect(fvm_object_call(context, root, "gotoAndStop", 1, &value, &ignored) == FVM_OK &&
        fvm_movieclip_advance(context, root, 1) == FVM_OK &&
        fvm_object_get(context, first.object, "tabIndex", &value) == FVM_OK && value.number == 20,
        "restore tab order after a backward seek");
}


/* EN: Restore button definitions and dispatch from the receiver's native tree.
 * RU: Восстановить определения кнопок и доставить событие в дереве получателя. */
void verify_transfer(FVM_Runtime *runtime, FVM_Context *source)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = start(source, button_film(true));
    unsigned char *wire = 0;
    size_t size = 0;
    expect(fvm_value_serialize(source, &value, &wire, &size) == FVM_OK, "serialize a button scene");
    FVM_Context *target = 0;
    expect(fvm_context_create(runtime, &target) == FVM_OK && fvm_standard_install(target) == FVM_OK,
        "create receiver");
    expect(fvm_value_deserialize(target, wire, size, &value) == FVM_OK && value.type == FVM_VALUE_OBJECT,
        "restore a button scene");
    fvm_serialized_free(wire);
    FVM_Object *root = value.object;
    expect(fvm_gc_pin(target, root) == FVM_OK && fvm_gc_collect(target, 0) == FVM_OK, "retain the transferred root");
    pointer(target, root, 18, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(target, root, 18, FVM_CLIP_EVENT_MOUSE_UP);
    expect(fvm_object_get(target, root, "seen", &value) == FVM_OK && value.type == FVM_VALUE_STRING &&
        !std::strcmp(value.string, "17"), "run the restored button action");
    fvm_context_destroy(target);
}


/* EN: File-authored scaling grid for three adjacent sixteen-pixel rectangles.
 * RU: Сетка масштабирования из файла для трёх соседних цветных прямоугольников. */
Bytes grid_film()
{
    Bytes sprite, grid, tags, empty;
    u16(sprite, 4);
    u16(sprite, 1);
    for (unsigned i = 0; i < 3; ++i)
    {
        tag(tags, 32, tile(i + 1, i));
        tag(sprite, 26, place(6, i + 1, i + 1, 320L * i, 0));
    }
    tag(sprite, 1, empty);
    tag(sprite, 0, empty);
    tag(tags, 39, sprite);
    u16(grid, 4);
    Bits rect;
    rect.put(16, 5);
    rect.put(320, 16);
    rect.put(640, 16);
    rect.put(80, 16);
    rect.put(240, 16);
    append(grid, rect.b);
    tag(tags, FVM_SWF_SCALING_GRID, grid);
    tag(tags, 26, place(38, 1, 4, 0, 0, "panel"));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    return movie(tags, 1);
}


/* EN: Attach a filled vector mask in the root timeline. / RU: Добавить векторную маску в корневую шкалу. */
FVM_Value draw_mask(FVM_Context *context, FVM_Object *root)
{
    FVM_Value args[2], mask, ignored;
    fvm_value_string(args, "mask");
    fvm_value_number(args + 1, 100);
    expect(fvm_object_call(context, root, "createEmptyMovieClip", 2, args, &mask) == FVM_OK &&
        mask.type == FVM_VALUE_OBJECT, "create mask clip");
    fvm_value_number(args, 0x0000ff);
    expect(fvm_object_call(context, mask.object, "beginFill", 1, args, &ignored) == FVM_OK, "begin mask fill");
    const double points[][2] = {{0, 0}, {10, 0}, {10, 32}, {0, 32}, {0, 0}};
    for (size_t i = 0; i < sizeof(points) / sizeof(points[0]); ++i)
    {
        fvm_value_number(args, points[i][0]);
        fvm_value_number(args + 1, points[i][1]);
        expect(fvm_object_call(context, mask.object, i ? "lineTo" : "moveTo", 2, args, &ignored) == FVM_OK,
            "draw mask contour");
    }
    expect(fvm_object_call(context, mask.object, "endFill", 0, 0, &ignored) == FVM_OK, "finish mask fill");
    return mask;
}


/* EN: Compare script mask geometry in both rendering and shape hit tests.
 * RU: Сверить маску скрипта в отрисовке и проверке попаданий по форме. */
void verify_script_mask(FVM_Context *context, FVM_Object *root, FVM_Object *target)
{
    FVM_Value mask = draw_mask(context, root);
    FVM_Value ignored, value;
    expect(fvm_object_call(context, target, "setMask", 1, &mask, &ignored) == FVM_OK, "set the sibling mask");
    pixel(context, root, 8, 8, 0);
    FVM_Value point[3];
    fvm_value_number(point, 18);
    fvm_value_number(point + 1, 8);
    fvm_value_boolean(point + 2, 1);
    expect(fvm_object_call(context, target, "hitTest", 3, point, &value) == FVM_OK && !value.boolean,
        "hitTest excludes covered geometry");
    fvm_value_number(point, 8);
    expect(fvm_object_call(context, target, "hitTest", 3, point, &value) == FVM_OK && value.boolean,
        "hitTest includes the mask interior");
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_NULL;
    expect(fvm_object_call(context, target, "setMask", 1, &value, &ignored) == FVM_OK, "remove script mask");
    pixel(context, root, 8, 8, 2);
    expect(fvm_object_call(context, target, "setMask", 1, &mask, &ignored) == FVM_OK &&
        fvm_object_call(context, mask.object, "removeMovieClip", 0, 0, &ignored) == FVM_OK, "detach active mask");
    pixel(context, root, 18, 8, 1);
}
}


int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "runtime");
    expect(fvm_context_create(runtime, &context) == FVM_OK, "context");
    expect(fvm_standard_install(context) == FVM_OK, "install MovieClip");
    verify_button(context, false);
    verify_button(context, true);
    verify_legacy_color_and_tab(context);
    verify_transfer(runtime, context);
    FVM_Object *masked = start(context, button_film(true, false, true));
    pointer(context, masked, 18, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, masked, 18, FVM_CLIP_EVENT_MOUSE_UP);
    FVM_Value seen;
    expect(fvm_object_get(context, masked, "seen", &seen) == FVM_OK && seen.type == FVM_VALUE_UNDEFINED,
        "an authored mask excludes outside input");
    pointer(context, masked, 8, FVM_CLIP_EVENT_MOUSE_DOWN);
    pointer(context, masked, 8, FVM_CLIP_EVENT_MOUSE_UP);
    expect(fvm_object_get(context, masked, "seen", &seen) == FVM_OK && seen.type == FVM_VALUE_STRING,
        "a masked button still receives input inside the mask");
    FVM_Object *root = start(context, grid_film());
    FVM_Value panel;
    expect(fvm_object_get(context, root, "panel", &panel) == FVM_OK && panel.type == FVM_VALUE_OBJECT, "grid instance");
    FVM_Value grid, coordinate;
    expect(fvm_object_get(context, panel.object, "scale9Grid", &grid) == FVM_OK && grid.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, grid.object, "x", &coordinate) == FVM_OK && coordinate.number == 16 &&
        fvm_object_get(context, grid.object, "width", &coordinate) == FVM_OK && coordinate.number == 16,
        "read the authored grid as a Rectangle in pixels");
    expect(fvm_object_set(context, panel.object, "scale9Grid", &grid) == FVM_OK, "set a grid override");
    fvm_value_number(&coordinate, 24);
    expect(fvm_object_set(context, grid.object, "x", &coordinate) == FVM_OK &&
        fvm_object_get(context, panel.object, "scale9Grid", &grid) == FVM_OK &&
        fvm_object_get(context, grid.object, "x", &coordinate) == FVM_OK && coordinate.number == 16,
        "grid setter copies the rectangle");
    verify_script_mask(context, root, panel.object);
    const FVM_Affine scale = {2, 0, 0, 1, 0, 0};
    expect(fvm_movieclip_set_matrix(context, panel.object, &scale) == FVM_OK, "resize grid");
    pixel(context, root, 8, 8, 0);
    pixel(context, root, 20, 8, 1);
    pixel(context, root, 88, 8, 2);
    const FVM_Affine rotate = {0, 2, -1, 0, 16, 0};
    expect(fvm_movieclip_set_matrix(context, panel.object, &rotate) == FVM_OK, "rotate grid");
    pixel(context, root, 8, 20, 1);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
}

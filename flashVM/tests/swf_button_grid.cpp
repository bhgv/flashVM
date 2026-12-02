/* Copyright (c) 2026 bhgv
 * EN: Drive authored buttons and nine-slice sprites through real input and raster paths.
 * RU: Проверка авторских кнопок и Scale9 через ввод и растеризацию.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "../src/swf/button_constants.h"
#include "../src/render/movie_raster.h"
#include "flashvm/clip_actions.h"
#include "flashvm/input.h"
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


/* EN: Check hover, press, outside release and parent-scope authored actions.
 * RU: Проверить наведение, нажатие, отпускание вне кнопки и область действий. */
void verify_button(FVM_Context *context, bool extended)
{
    FVM_Object *root = start(context, button_film(extended));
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

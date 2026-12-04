/* Copyright (c) 2026 bhgv
 * EN: Drive encoded display effects through the SWF importer, timeline and raster replay.
 * RU: Проверка эффектов через импорт SWF, шкалу и воспроизведение растровой записи.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "flashvm/serialization.h"
#include "flashvm/swf.h"
#include "../src/render/movie_raster.h"
#include "../src/render/display_effects.hpp"


/* EN: Stop at the violated pixel or timeline contract. / RU: Сообщить о первой ошибке проверки. */
static void expect(bool ok, const char *description)
{
    if (!ok)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Author a 16-pixel solid square; the fixture puts the first RGBA after its style header.
 * RU: Задать одноцветный квадрат 16 пикселей с RGBA сразу за заголовком стиля. */
static Bytes solid(unsigned id, unsigned char red, unsigned char green, unsigned char blue,
    unsigned char alpha = 255)
{
    Bytes result = shape(id, 32);
    result[13] = red;
    result[14] = green;
    result[15] = blue;
    result[16] = alpha;
    return result;
}


/* EN: Add a PlaceObject3 effect byte and a list only when it is present.
 * RU: Добавить байт флагов PlaceObject3 и список при его наличии. */
static Bytes effect(unsigned flags, unsigned depth, unsigned id, long shift,
    unsigned mode, const Bytes *filters)
{
    Bytes original = place(flags, depth, id, shift, 0);
    Bytes result;
    result.push_back(original[0]);
    result.push_back(filters ? 3 : 2);
    for (size_t i = 1; i < original.size(); ++i)
    {
        result.push_back(original[i]);
    }
    if (filters)
    {
        append(result, *filters);
    }
    result.push_back((unsigned char)mode);
    return result;
}


/* EN: Encode one filter chain consisting of blur and a red/blue matrix permutation.
 * RU: Закодировать размытие и матрицу, меняющую красный и синий каналы местами. */
static Bytes filter_chain()
{
    Bytes list;
    list.push_back(2);
    list.push_back(1);
    u32(list, 3U << 16);
    u32(list, 1U << 16);
    list.push_back(8);
    list.push_back(6);
    for (unsigned index = 0; index < 20; ++index)
    {
        u32(list, index == 2 || index == 6 || index == 10 || index == 18 ? 0x3f800000UL : 0);
    }
    return list;
}


/* EN: Build a two-frame movie which clears the blend and filters in the second frame.
 * RU: Собрать фильм, где второй кадр снимает специальное смешивание и фильтры. */
static Bytes film(bool blend)
{
    Bytes tags, empty;
    tag(tags, 32, solid(9, 160, 100, 40));
    tag(tags, 32, solid(10, 128, 200, 80));
    if (blend)
    {
        Bytes sprite;
        u16(sprite, 11);
        u16(sprite, 1);
        tag(sprite, 26, place(6, 1, 10, 0, 0));
        tag(sprite, 1, empty);
        tag(sprite, 0, empty);
        tag(tags, 39, sprite);
        tag(tags, 26, place(6, 1, 9, 0, 0));
        tag(tags, 70, effect(6, 2, 11, 0, 3, 0));
    }
    else
    {
        Bytes filters = filter_chain();
        tag(tags, 70, effect(6, 2, 10, 80, 1, &filters));
    }
    tag(tags, 1, empty);
    Bytes no_filters(1);
    no_filters[0] = 0;
    tag(tags, 70, effect(1, 2, 0, 0, 1, &no_filters));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes bytes = movie(tags, 2);
    bytes[3] = 8;
    return bytes;
}


/* EN: Compare direct RGBA with a captured layer and check the prescribed interior and halo.
 * RU: Сверить RGBA с записью группы и проверить внутренний цвет и ореол. */
static void verify(FVM_Context *context, FVM_Object *root, bool blend, bool active)
{
    const unsigned width = 32;
    const unsigned height = 16;
    unsigned char pixels[width * height * 4] = {0};
    FVM_RasterSurface target = {pixels, width, height, width * 4};
    const FVM_Result drawn = fvm_movieclip_render(context, root, &target);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (drawn == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    expect(drawn == FVM_OK, "render effect");
    const unsigned char expected_blend[] = {80, 78, 13, 255};
    const unsigned char expected_filter[] = {80, 200, 128, 255};
    const unsigned char expected_plain[] = {128, 200, 80, 255};
    const unsigned char *expected = !active ? expected_plain : blend ? expected_blend : expected_filter;
    expect(!std::memcmp(pixels + (6 * width + 10) * 4, expected, 4), "unambiguous interior color");
    if (!blend)
    {
        const unsigned char *edge = pixels + (6 * width + 3) * 4;
        expect(active ? edge[3] > 0 && edge[3] < 255 : edge[3] != 255, "blur extends partial edge coverage");
    }
    unsigned char copied[sizeof(pixels)] = {0};
    FVM_RasterSurface replay = {copied, width, height, width * 4};
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor zero = {0, 0, 0, 0};
    FVM_MovieRaster *recording = 0;
    expect(fvm_movie_raster_capture(context, root, &view, width, height, zero, &recording) == FVM_OK,
        "capture the actual scene");
    const FVM_Result replayed = fvm_movie_raster_draw(recording, &replay);
    fvm_movie_raster_destroy(recording);
    expect(replayed == FVM_OK && !std::memcmp(copied, pixels, sizeof(pixels)), "detached replay matches");
}


/* EN: Drive the same paint through the ActionScript blendMode setter and getter.
 * RU: Проверить ту же отрисовку через запись и чтение свойства blendMode. */
static void script_blend(FVM_Context *context, FVM_Object *root)
{
    FVM_Value depth, child, mode;
    fvm_value_number(&depth, 2 - 16384);
    expect(fvm_object_call(context, root, "getInstanceAtDepth", 1, &depth, &child) == FVM_OK &&
        child.type == FVM_VALUE_OBJECT, "resolve the blended instance");
    expect(fvm_object_get(context, child.object, "blendMode", &mode) == FVM_OK &&
        mode.type == FVM_VALUE_STRING && !std::strcmp(mode.string, "multiply"), "authored blendMode");
    fvm_value_string(&mode, "missing");
    expect(fvm_object_set(context, child.object, "blendMode", &mode) == FVM_OK, "reset with an unknown mode");
    expect(fvm_object_get(context, child.object, "blendMode", &mode) == FVM_OK &&
        mode.type == FVM_VALUE_STRING && !std::strcmp(mode.string, "normal"), "unknown mode selects normal");
    verify(context, root, true, false);
    fvm_value_number(&mode, FVM_BLEND_MULTIPLY);
    expect(fvm_object_set(context, child.object, "blendMode", &mode) == FVM_OK, "select numeric multiply");
    verify(context, root, true, true);
}


/* EN: Read one object-valued member needed by the filter fixture.
 * RU: Прочитать свойство с объектом для проверки фильтров. */
static FVM_Object *object_at(FVM_Context *context, FVM_Object *owner, const char *name)
{
    FVM_Value value;
    expect(fvm_object_get(context, owner, name, &value) == FVM_OK && value.type == FVM_VALUE_OBJECT, name);
    return value.object;
}


/* EN: Wrap a borrowed object as a fixture argument. / RU: Обернуть объект для тестового вызова. */
static FVM_Value object_value(FVM_Object *object)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = object;
    return value;
}


/* EN: Sample beyond the placer's right edge where only the green GlowFilter can be visible.
 * RU: Проверить пиксель правее края фигуры, где виден только зелёный GlowFilter. */
static void verify_script_halo(FVM_Context *context, FVM_Object *root, bool active)
{
    unsigned char pixels[32 * 16 * 4] = {0};
    FVM_RasterSurface target = {pixels, 32, 16, 32 * 4};
    const FVM_Result rendered = fvm_movieclip_render(context, root, &target);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (rendered == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    expect(rendered == FVM_OK, "render assigned filter");
    const unsigned char *halo = pixels + (6 * 32 + 17) * 4;
    expect(active ? halo[3] > 0 && halo[1] > halo[0] && halo[1] > halo[2] : halo[3] == 0,
        "set or clear outer glow pixels");
}


/* EN: Exercise typed copy-in and copy-out plus graph transport of the live display effect.
 * RU: Проверить типизированные копии при записи и чтении, а также перенос эффекта с графом сцены. */
static void script_filters(FVM_Runtime *runtime, FVM_Context *context, FVM_Object *root)
{
    FVM_Value depth, child, color;
    fvm_value_number(&depth, 2 - 16384);
    expect(fvm_object_call(context, root, "getInstanceAtDepth", 1, &depth, &child) == FVM_OK &&
        child.type == FVM_VALUE_OBJECT, "resolve filter target");
    fvm_value_number(&color, 0x00ff00);
    FVM_Object *shade = 0, *blur = 0, *list = 0;
    expect(fvm_construct(context, "flash.filters.GlowFilter", 1, &color, &shade) == FVM_OK,
        "construct GlowFilter");
    FVM_Value diameters[2];
    fvm_value_number(&diameters[0], 0);
    fvm_value_number(&diameters[1], 0);
    expect(fvm_construct(context, "flash.filters.BlurFilter", 2, diameters, &blur) == FVM_OK &&
        fvm_construct(context, "Array", 0, 0, &list) == FVM_OK, "construct blur and array");
    const FVM_Value glow = object_value(shade);
    const FVM_Value neutral = object_value(blur);
    FVM_Value array = object_value(list);
    expect(fvm_object_set(context, array.object, "1", &glow) == FVM_OK &&
        fvm_object_set(context, array.object, "0", &neutral) == FVM_OK &&
        fvm_object_set(context, child.object, "filters", &array) == FVM_OK, "assign in numeric order");

    FVM_Object *snapshot = object_at(context, child.object, "filters");
    FVM_Object *first = object_at(context, snapshot, "0");
    FVM_Object *copied = object_at(context, snapshot, "1");
    FVM_Value read, clone;
    expect(snapshot != array.object && first != neutral.object && copied != glow.object &&
        fvm_object_get(context, first, "blurX", &read) == FVM_OK && read.number == 0 &&
        fvm_object_call(context, copied, "clone", 0, 0, &clone) == FVM_OK &&
        clone.type == FVM_VALUE_OBJECT && clone.object != copied &&
        fvm_object_get(context, clone.object, "color", &read) == FVM_OK && read.number == 0x00ff00,
        "get an independent typed copy");
    fvm_value_number(&color, 0xff0000);
    expect(fvm_object_set(context, glow.object, "color", &color) == FVM_OK &&
        fvm_object_set(context, copied, "color", &color) == FVM_OK, "mutate both script copies");
    verify_script_halo(context, root, true);

    FVM_Context *receiver = 0;
    const FVM_Value original = object_value(root);
    FVM_Value restored;
    unsigned char *wire = 0;
    size_t size = 0;
    expect(fvm_value_serialize(context, &original, &wire, &size) == FVM_OK, "serialize live filtered clip");
    expect(fvm_context_create(runtime, &receiver) == FVM_OK && fvm_standard_install(receiver) == FVM_OK &&
        fvm_value_deserialize(receiver, wire, size, &restored) == FVM_OK && restored.type == FVM_VALUE_OBJECT,
        "restore live filtered clip");
    fvm_serialized_free(wire);
    verify_script_halo(receiver, restored.object, true);
    fvm_context_destroy(receiver);

    FVM_Object *empty = 0;
    expect(fvm_construct(context, "Array", 0, 0, &empty) == FVM_OK, "construct empty array");
    array = object_value(empty);
    expect(fvm_object_set(context, child.object, "filters", &array) == FVM_OK, "clear script filters");
    verify_script_halo(context, root, false);
}


/* EN: Encode one remaining filter record with independently visible output.
 * RU: Закодировать ещё один фильтр с независимо проверяемым результатом. */
static Bytes filter_record(unsigned kind)
{
    Bytes result;
    result.push_back(1);
    result.push_back((unsigned char)kind);
    if (kind == FVM_FILTER_CONVOLUTION)
    {
        result.push_back(1);
        result.push_back(1);
        u32(result, 0x3f800000UL); /* A divisor of 1. */
        u32(result, 0x42800000UL); /* A bias of 64. */
        u32(result, 0);            /* Zero kernel, so RGB is exactly the bias. */
        u32(result, 0);
        result.push_back(1);      /* Preserve source alpha. */
        return result;
    }
    const bool gradient = kind == FVM_FILTER_GRADIENT_GLOW || kind == FVM_FILTER_GRADIENT_BEVEL;
    if (gradient)
    {
        result.push_back(1);
    }
    u32(result, 0xff00ff00UL); /* Green for the visible outer effect. */
    if (kind == FVM_FILTER_BEVEL)
    {
        u32(result, 0xffff0000UL);
    }
    if (gradient)
    {
        result.push_back(255);
    }
    u32(result, 3U << 16);
    u32(result, 1U << 16);
    if (kind != FVM_FILTER_GLOW)
    {
        u32(result, 0); /* Displace rightwards. */
        u32(result, 3U << 16);
    }
    u16(result, 256);
    result.push_back(33); /* Keep the source and use one blur pass. */
    return result;
}


/* EN: Render an authored filter or a Layer with an alpha-modifying child.
 * RU: Отрисовать заданный фильтр или Layer с дочерним изменением альфы. */
static bool scene_pixels(FVM_Context *context, const Bytes &tags, unsigned char *pixels)
{
    Bytes bytes = movie(tags, 1);
    FVM_Object *root = 0;
    expect(fvm_movieclip_load_swf(context, bytes.begin(), bytes.size(), "effect", &root) == FVM_OK && root,
        "import the authored effect");
    expect(fvm_gc_pin(context, root) == FVM_OK && fvm_movieclip_advance(context, root, 1) == FVM_OK,
        "advance the authored effect");
    FVM_RasterSurface target = {pixels, 32, 16, 32 * 4};
    const FVM_Result rendered = fvm_movieclip_render(context, root, &target);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (rendered == FVM_UNSUPPORTED)
    {
        return false;
    }
#endif
    expect(rendered == FVM_OK, "render the authored effect");
    return true;
}


/* EN: Verify filtered pixels outside the source and the exact convolution color.
 * RU: Проверить пиксели фильтров вне фигуры и точный цвет ядра свёртки. */
static void verify_filter(FVM_Context *context, unsigned kind)
{
    Bytes tags, empty;
    tag(tags, 32, solid(9, 160, 100, 40));
    Bytes filter = filter_record(kind);
    tag(tags, 70, effect(6, 1, 9, 160, 1, &filter));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    unsigned char pixels[32 * 16 * 4] = {0};
    if (!scene_pixels(context, tags, pixels))
    {
        return;
    }
    if (kind == FVM_FILTER_CONVOLUTION)
    {
        const unsigned char result[] = {64, 64, 64, 255};
        expect(!std::memcmp(pixels + (6 * 32 + 10) * 4, result, 4), "convolution biases retained RGB");
    }
    else
    {
        const unsigned column = kind == FVM_FILTER_GLOW ? 7 : 24;
        const unsigned char *halo = pixels + (6 * 32 + column) * 4;
        if (!(halo[1] > halo[0] && halo[1] > halo[2] && halo[3] > 0))
        {
            std::fprintf(stderr, "Filter %u halo at column %u: rgba=%u,%u,%u,%u\n",
                kind, column, (unsigned)halo[0], (unsigned)halo[1], (unsigned)halo[2], (unsigned)halo[3]);
            expect(false, "render the green outer effect");
        }
    }
}


/* EN: Test Alpha and Erase against siblings in an authored Layer subtree.
 * RU: Проверить Alpha и Erase относительно соседей в заданной группе Layer. */
static void verify_layer(FVM_Context *context, unsigned mode)
{
    Bytes tags, sprite, empty;
    tag(tags, 32, solid(9, 160, 100, 40));
    tag(tags, 32, solid(10, 0, 0, 0, 128));
    u16(sprite, 11);
    u16(sprite, 1);
    tag(sprite, 26, place(6, 1, 9, 0, 0));
    tag(sprite, 70, effect(6, 2, 10, 160, mode, 0));
    tag(sprite, 1, empty);
    tag(sprite, 0, empty);
    tag(tags, 39, sprite);
    tag(tags, 70, effect(6, 1, 11, 0, FVM_BLEND_LAYER, 0));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    unsigned char pixels[32 * 16 * 4] = {0};
    if (scene_pixels(context, tags, pixels))
    {
        const unsigned char *overlap = pixels + (6 * 32 + 10) * 4;
        const unsigned char *outside = pixels + (6 * 32 + 3) * 4;
        expect(overlap[0] == 160 && overlap[3] == (mode == FVM_BLEND_ALPHA ? 128 : 127), "keep layer RGB");
        expect(outside[3] == (mode == FVM_BLEND_ALPHA ? 0 : 255), "apply alpha to the entire isolated layer");
    }
}


/* EN: Run both timelines through initial playback, in-place clearing and loop restoration.
 * RU: Проверить обе шкалы при запуске, снятии эффектов и повторном первом кадре. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK, "config");
    expect(fvm_runtime_create(&config, &runtime) == FVM_OK, "runtime");
    expect(fvm_context_create(runtime, &context) == FVM_OK, "context");
    expect(fvm_standard_install(context) == FVM_OK, "standard objects");
    for (unsigned variant = 0; variant < 2; ++variant)
    {
        bool blend = variant == 0;
        Bytes bytes = film(blend);
        expect(fvm_load_memory(context, bytes.begin(), bytes.size()) == FVM_OK, "load PlaceObject3 movie");
        FVM_Object *root = 0;
        expect(fvm_swf_root(context, &root) == FVM_OK && root, "import effects");
        for (unsigned tick = 0; tick < 3; ++tick)
        {
            expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "play effects");
            verify(context, root, blend, tick != 1);
            if (blend && !tick)
            {
                script_blend(context, root);
                script_filters(runtime, context, root);
            }
        }
    }
    const unsigned filters[] = {FVM_FILTER_SHADOW, FVM_FILTER_GLOW, FVM_FILTER_BEVEL, FVM_FILTER_GRADIENT_GLOW,
        FVM_FILTER_CONVOLUTION, FVM_FILTER_GRADIENT_BEVEL};
    for (size_t index = 0; index < sizeof(filters) / sizeof(filters[0]); ++index)
    {
        verify_filter(context, filters[index]);
    }
    verify_layer(context, FVM_BLEND_ALPHA);
    verify_layer(context, FVM_BLEND_ERASE);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

/* Copyright (c) 2026 bhgv
 * EN: Exercise both outline font generations through a live TextField.
 * RU: Проверка двух поколений встроенных шрифтов в живом TextField.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "flashvm/serialization.h"
#include "flashvm/standard_text.h"
#include "flashvm/swf.h"
#ifdef FVM_HAS_FONTS
#include "fixtures/font_data.h"
#endif


/* EN: Stop on the first failure and name the contract.
 * RU: Остановиться при первой ошибке и сообщить нарушенный контракт. */
static void expect(bool ok, const char *description)
{
    if (!ok)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Encode one signed axis-aligned SWF glyph edge.
 * RU: Закодировать знаковое ребро глифа вдоль координатной оси. */
static void edge(Bits &bits, long delta, bool vertical)
{
    bits.put(1, 1);
    bits.put(1, 1);
    bits.put(13, 4);
    bits.put(0, 1);
    bits.put(vertical ? 1 : 0, 1);
    bits.put((unsigned long)delta, 15);
}


/* EN: Form one filled rectangular glyph rising above the pen origin.
 * RU: Создать залитый прямоугольный глиф выше базовой линии. */
static Bytes glyph(long width, long height)
{
    Bits bits;
    bits.put(1, 4);
    bits.put(0, 4);
    bits.put(0, 1);
    bits.put(2, 5);
    bits.put(1, 1);
    edge(bits, width, false);
    edge(bits, -height, true);
    edge(bits, -width, false);
    edge(bits, height, true);
    bits.put(0, 6);
    return bits.b;
}


/* EN: Encode a two-glyph embedded font with explicit bounds, colorless paths and advances.
 * RU: Закодировать встроенный шрифт из двух глифов с контурами и шагами пера. */
static Bytes font(unsigned int tag_kind)
{
    const long factor = tag_kind == 75 ? 20 : 1;
    const Bytes first = glyph(384 * factor, 512 * factor);
    const Bytes second = glyph(640 * factor, 320 * factor);
    Bytes font;
    u16(font, 9);
    font.push_back(0x84);
    font.push_back(0);
    font.push_back(16);
    const char name[] = "Embedded fixture";
    for (size_t i = 0; i + 1 < sizeof(name); ++i)
    {
        font.push_back(name[i]);
    }
    u16(font, 2);
    u16(font, 6);
    u16(font, 6 + (unsigned int)first.size());
    u16(font, 6 + (unsigned int)(first.size() + second.size()));
    append(font, first);
    append(font, second);
    u16(font, 'A');
    u16(font, 0x0416);
    u16(font, (unsigned int)(800 * factor));
    u16(font, (unsigned int)(224 * factor));
    u16(font, (unsigned int)(32 * factor));
    u16(font, (unsigned int)(512 * factor));
    u16(font, (unsigned int)(768 * factor));
    font.push_back(0); /* Empty RECT for each optional metric bound. */
    font.push_back(0);
    u16(font, 0);
    return font;
}


/* EN: Assemble an authored TextField template and one placement.
 * RU: Собрать шаблон TextField и одно размещение на шкале. */
static Bytes movie_bytes(unsigned int tag_kind)
{
    Bytes field, tags, empty;
    u16(field, 3);
    Bits bounds;
    bounds.put(12, 5);
    bounds.put(0, 12);
    bounds.put(1000, 12);
    bounds.put(0, 12);
    bounds.put(600, 12);
    append(field, bounds.b);
    field.push_back(0x85); /* Initial value, font ID and RGBA text color. */
    field.push_back(0x01); /* UseOutlines. */
    u16(field, 9);
    u16(field, 480);
    field.push_back(0x22);
    field.push_back(0xa6);
    field.push_back(0x4a);
    field.push_back(0xff);
    field.push_back(0); /* An unbound field. */
    text(field, "A");
    tag(tags, tag_kind, font(tag_kind));
    tag(tags, 37, field);
    tag(tags, 26, place(0x26, 1, 3, 0, 0, "caption"));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes result = movie(tags, 1);
    result[3] = tag_kind == 75 ? 8 : 4;
    return result;
}


#ifdef FVM_HAS_FONTS
/* EN: Read the field's public textWidth in pixels.
 * RU: Прочитать открытое свойство textWidth в пикселях. */
static double width(FVM_Context *context, FVM_Object *field)
{
    FVM_Value value;
    expect(fvm_object_get(context, field, "textWidth", &value) == FVM_OK && value.type == FVM_VALUE_NUMBER,
        "read the measured width");
    return value.number;
}


/* EN: Compare the captured outline with the actual placed field on the first frame.
 * RU: Сверить пиксели встроенного контура с полем, размещённым в первом кадре. */
static void render(FVM_Context *context, FVM_Object *root)
{
    unsigned char rgba[50 * 30 * 4] = {0};
    FVM_RasterSurface surface = {rgba, 50, 30, 200};
    const FVM_Result rendered = fvm_movieclip_render(context, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (rendered == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    const unsigned char expected[] = {0x22, 0xa6, 0x4a, 0xff};
    expect(rendered == FVM_OK && !std::memcmp(rgba + (10 * 50 + 4) * 4, expected, sizeof(expected)),
        "paint the authored color inside the glyph without a host face");
}


/* [GC:] EN: Compare the measured and rendered outline before and after transfer.
 * RU: Сверить метрики и пиксели контура до и после переноса. */
static void verify(FVM_Runtime *runtime, FVM_Context *context, FVM_Object *root)
{
    FVM_Value field, value, format;
    expect(fvm_object_get(context, root, "caption", &field) == FVM_OK && field.type == FVM_VALUE_OBJECT,
        "resolve the authored TextField");
    expect(fvm_object_get(context, field.object, "embedFonts", &value) == FVM_OK &&
        value.type == FVM_VALUE_BOOLEAN && value.boolean, "the native field uses its embedded face");
    expect(fvm_object_call(context, field.object, "getTextFormat", 0, 0, &format) == FVM_OK &&
        format.type == FVM_VALUE_OBJECT && fvm_object_get(context, format.object, "font", &value) == FVM_OK &&
        value.type == FVM_VALUE_STRING && !std::strcmp(value.string, "Embedded fixture"), "keep the public face name");
    expect(width(context, field.object) == 12, "first glyph uses its 1/2-em advance at 24 pixels");
    render(context, root);
    fvm_value_string(&value, "\xd0\x96");
    expect(fvm_object_set(context, field.object, "text", &value) == FVM_OK && width(context, field.object) == 18,
        "edit to a Cyrillic glyph using the authored 16-bit code map and advance");

    fvm_value_number(&value, 20);
    expect(fvm_object_set(context, format.object, "size", &value) == FVM_OK &&
        fvm_object_call(context, field.object, "setTextFormat", 1, &format, &value) == FVM_OK &&
        width(context, field.object) == 15, "formatting reuses the embedded family at a new size");

    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = root;
    unsigned char *wire = 0;
    size_t bytes = 0;
    expect(fvm_value_serialize(context, &value, &wire, &bytes) == FVM_OK, "serialize a live outline-backed field");
    FVM_Context *receiver = 0;
    expect(fvm_context_create(runtime, &receiver) == FVM_OK && fvm_standard_install(receiver) == FVM_OK &&
        fvm_standard_text_install(receiver) == FVM_OK,
        "create a receiver without device fonts");
    expect(fvm_value_deserialize(receiver, wire, bytes, &value) == FVM_OK && value.type == FVM_VALUE_OBJECT &&
        fvm_object_get(receiver, value.object, "caption", &field) == FVM_OK && field.type == FVM_VALUE_OBJECT &&
        width(receiver, field.object) == 15, "restore the private face and edited glyph width");
    fvm_serialized_free(wire);
    expect(fvm_object_get(receiver, field.object, "embedFonts", &value) == FVM_OK && value.boolean,
        "restore embedded mode in the receiving context");
    fvm_value_boolean(&value, 0);
    expect(fvm_object_set(receiver, field.object, "embedFonts", &value) == FVM_NOT_FOUND &&
        width(receiver, field.object) == 15, "failed device switch preserves the layout");
    expect(fvm_standard_text_register_font(receiver, "Embedded fixture", fvm_test_font, sizeof(fvm_test_font), 0) ==
        FVM_OK, "a device font of the same family registers independently");
    expect(fvm_object_set(receiver, field.object, "embedFonts", &value) == FVM_OK &&
        fvm_object_get(receiver, field.object, "embedFonts", &value) == FVM_OK && !value.boolean,
        "switch to the registered device font");
    fvm_value_boolean(&value, 1);
    expect(fvm_object_set(receiver, field.object, "embedFonts", &value) == FVM_OK &&
        width(receiver, field.object) == 15, "switch back to the authored outline at the same size");
    fvm_context_destroy(receiver);
}
#endif


/* EN: Load the two supported wire generations independently and exercise placement.
 * RU: Загрузить оба формата встроенного шрифта и проверить размещение. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "runtime");
    const unsigned int tags[] = {48, 75};
    for (size_t i = 0; i < sizeof(tags) / sizeof(tags[0]); ++i)
    {
        FVM_Context *context = 0;
        expect(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK,
            "context");
        Bytes bytes = movie_bytes(tags[i]);
        expect(fvm_load_memory(context, bytes.begin(), bytes.size()) == FVM_OK, "load outline field movie");
        FVM_Object *root = 0;
        expect(fvm_swf_root(context, &root) == FVM_OK && root, "import outline field and font");
        const FVM_Result placed = fvm_movieclip_advance(context, root, 1);
#ifdef FVM_HAS_FONTS
        expect(placed == FVM_OK, "place an embedded-font TextField without device fonts");
        verify(runtime, context, root);
#else
        expect(placed == FVM_UNSUPPORTED, "explicitly report a missing dynamic text layout backend");
#endif
        fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

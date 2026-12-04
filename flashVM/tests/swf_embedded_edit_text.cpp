/* Copyright (c) 2026 bhgv
 * EN: Exercise both outline font generations through a live TextField.
 * RU: Проверка двух поколений встроенных шрифтов в живом TextField.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "flashvm/serialization.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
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
static Bytes font(unsigned int tag_kind, bool alternate = false, bool kerning = false, bool bold = false)
{
    const long factor = tag_kind == 75 ? 20 : 1;
    const Bytes first = glyph(384 * factor, 512 * factor);
    const Bytes second = glyph(640 * factor, 320 * factor);
    Bytes font;
    u16(font, bold ? 10 : 9);
    font.push_back(bold ? 0x85 : 0x84);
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
    u16(font, kerning ? (unsigned int)'V' : 0x0416);
    u16(font, (unsigned int)(800 * factor));
    u16(font, (unsigned int)(224 * factor));
    u16(font, (unsigned int)(32 * factor));
    u16(font, (unsigned int)((alternate ? 320 : 512) * factor));
    u16(font, (unsigned int)(768 * factor));
    font.push_back(0); /* Empty RECT for each optional metric bound. */
    font.push_back(0);
    u16(font, kerning ? 1 : 0);
    if (kerning)
    {
        u16(font, 'A');
        u16(font, 'V');
        u16(font, (unsigned int)(-128 * factor));
    }
    return font;
}


/* EN: Assemble an authored TextField template and one placement.
 * RU: Собрать шаблон TextField и одно размещение на шкале. */
static Bytes movie_bytes(unsigned int tag_kind, bool imported = false)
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
    u16(field, imported ? 23 : 9);
    u16(field, 480);
    field.push_back(0x22);
    field.push_back(0xa6);
    field.push_back(0x4a);
    field.push_back(0xff);
    field.push_back(0); /* An unbound field. */
    text(field, "A");
    if (imported)
    {
        Bytes source;
        text(source, "faces.swf");
        if (tag_kind == 75)
        {
            source.push_back(1);
            source.push_back(0);
        }
        u16(source, 1);
        u16(source, 23);
        text(source, "SharedFace");
        tag(tags, tag_kind == 75 ? 71 : 57, source);
    }
    else
    {
        tag(tags, tag_kind, font(tag_kind));
    }
    tag(tags, 37, field);
    tag(tags, 26, place(0x26, 1, 3, 0, 0, "caption"));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes result = movie(tags, 1);
    result[3] = tag_kind == 75 ? 8 : imported ? 7 : 4;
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


/* EN: Append a bounded AVM1 Push action with one operand.
 * RU: Добавить ограниченную команду AVM1 Push с одним операндом. */
static void push(Bytes &actions, const Bytes &operand)
{
    actions.push_back(0x96);
    u16(actions, (unsigned int)operand.size());
    append(actions, operand);
}


/* EN: Build a font-only SWF with AVM1 creating its TextField through the normal player.
 * RU: Построить SWF со шрифтом, создающий TextField обычной командой AVM1. */
static Bytes script_movie(bool alternate)
{
    Bytes tags, actions, empty, operand;
    tag(tags, 75, font(75, alternate, true));
    tag(tags, 75, font(75, !alternate, true, true));
    const unsigned int reversed[] = {30, 50, 0, 0, 1};
    for (size_t i = 0; i < sizeof(reversed) / sizeof(reversed[0]); ++i)
    {
        operand.clear();
        operand.push_back(7);
        u32(operand, reversed[i]);
        push(actions, operand);
    }
    operand.clear();
    operand.push_back(0);
    text(operand, "caption");
    push(actions, operand);
    operand.clear();
    operand.push_back(7);
    u32(operand, 6);
    push(actions, operand);
    operand.clear();
    operand.push_back(0);
    text(operand, "this");
    push(actions, operand);
    actions.push_back(0x1c); /* GetVariable. */
    operand.clear();
    operand.push_back(0);
    text(operand, "createTextField");
    push(actions, operand);
    actions.push_back(0x52); /* CallMethod. */
    actions.push_back(0x17); /* Pop. */
    actions.push_back(0);
    tag(tags, 12, actions);
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes result = movie(tags, 1);
    result[3] = 8;
    return result;
}


/* EN: Select a family and the kerning policy using a real TextFormat.
 * RU: Выбрать семейство и кернинг через настоящий TextFormat. */
static void format(FVM_Context *context, FVM_Object *field, const char *family,
    const char *method, bool kern, bool bold = false)
{
    FVM_Object *style = 0;
    expect(fvm_construct(context, "TextFormat", 0, 0, &style) == FVM_OK, "construct TextFormat");
    FVM_Value value, argument, ignored;
    fvm_value_string(&value, family);
    expect(fvm_object_set(context, style, "font", &value) == FVM_OK, "set family name");
    fvm_value_number(&value, 16);
    expect(fvm_object_set(context, style, "size", &value) == FVM_OK, "set embedded pixel size");
    fvm_value_boolean(&value, kern);
    expect(fvm_object_set(context, style, "kerning", &value) == FVM_OK, "set kerning mode");
    fvm_value_boolean(&value, bold);
    expect(fvm_object_set(context, style, "bold", &value) == FVM_OK, "set face style");
    fvm_value_undefined(&argument);
    argument.type = FVM_VALUE_OBJECT;
    argument.object = style;
    expect(fvm_object_call(context, field, method, 1, &argument, &ignored) == FVM_OK,
        "apply the scoped family and pair-kerning policy");
}


/* [GC:] EN: Verify that identical names in two source movies retain different metrics.
 * RU: Проверить разные метрики одноимённых семейств в двух исходных фильмах. */
static void verify_script_scope(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    FVM_Context *context = 0;
    expect(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK,
        "create a context without device fonts");
    const FVM_Result execution = fvm_execution_set_mode(context, mode, 0);
    if (execution == FVM_UNSUPPORTED && mode == FVM_EXECUTION_JIT)
    {
        fvm_context_destroy(context);
        return;
    }
    expect(execution == FVM_OK, "select AVM1 execution mode");
    const Bytes first = script_movie(false), second = script_movie(true);
    FVM_Object *root = 0, *child = 0;
    expect(fvm_load_memory(context, first.begin(), first.size()) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        fvm_movieclip_load_child_swf(context, root, second.begin(), second.size(), "second", &child) == FVM_OK,
        "load two same-name font scopes");
    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "run the SWF calls to createTextField");
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    expect(fvm_execution_get_stats(context, &stats) == FVM_OK, "observe the two AVM1 frame entries");
    if (mode == FVM_EXECUTION_JIT && fvm_jit_available())
    {
        expect(stats.native_entries >= 2, "both font scopes ran native AVM1");
    }
    if (mode == FVM_EXECUTION_INTERPRETER)
    {
        expect(stats.interpreter_entries >= 2 && !stats.native_entries, "both font scopes ran interpreted AVM1");
    }
    FVM_Value fields[2], value;
    expect(fvm_object_get(context, root, "caption", fields) == FVM_OK && fields[0].type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, child, "caption", fields + 1) == FVM_OK && fields[1].type == FVM_VALUE_OBJECT,
        "get both script-created fields");
    FVM_Value defaults;
    expect(fvm_object_call(context, fields[0].object, "getNewTextFormat", 0, 0, &defaults) == FVM_OK &&
        defaults.type == FVM_VALUE_OBJECT, "read the default TextFormat of a script field");
#if defined(MAC)
    const char *family = "Times";
#else
    const char *family = "Times New Roman";
#endif
    expect(fvm_object_get(context, defaults.object, "font", &value) == FVM_OK && value.type == FVM_VALUE_STRING &&
        !std::strcmp(value.string, family) &&
        fvm_object_get(context, defaults.object, "leading", &value) == FVM_OK && value.number == 0 &&
        fvm_object_get(context, defaults.object, "bullet", &value) == FVM_OK &&
        value.type == FVM_VALUE_BOOLEAN && !value.boolean &&
        fvm_object_get(context, defaults.object, "url", &value) == FVM_OK &&
        value.type == FVM_VALUE_STRING && !fvm_value_string_size(&value) &&
        fvm_object_get(context, defaults.object, "target", &value) == FVM_OK &&
        value.type == FVM_VALUE_STRING && !fvm_value_string_size(&value), "match the runtime TextFormat defaults");
    for (size_t i = 0; i < 2; ++i)
    {
        FVM_Object *field = fields[i].object;
        if (i == 0)
        {
            format(context, field, "eMbEdDeD fixture", "setNewTextFormat", true);
        }
        fvm_value_boolean(&value, 1);
        expect(fvm_object_set(context, field, "embedFonts", &value) == FVM_OK, "opt into the source catalog");
        if (i == 1)
        {
            format(context, field, "Embedded fixture", "setNewTextFormat", true);
        }
        fvm_value_string(&value, "AV");
        expect(fvm_object_set(context, field, "text", &value) == FVM_OK &&
            width(context, field) == (i == 0 ? 18 : 15), "use the local advances and signed pair adjustment");
        format(context, field, "Embedded fixture", "setTextFormat", true, true);
        expect(width(context, field) == (i == 0 ? 15 : 18), "find the requested bold face inside the same source");
        format(context, field, "Embedded fixture", "setTextFormat", false);
        expect(width(context, field) == (i == 0 ? 20 : 17), "kerning=false restores the original advances");
        format(context, field, "Embedded fixture", "setNewTextFormat", false);
        fvm_value_boolean(&value, 1);
        expect(fvm_object_set(context, field, "html", &value) == FVM_OK, "enable HTML interpretation");
        fvm_value_string(&value, "<font color='#000000' kerning='1'>AV</font>");
        expect(fvm_object_set(context, field, "htmlText", &value) == FVM_OK &&
            width(context, field) == (i == 0 ? 18 : 15), "a uniform HTML font can enable kerning");
        fvm_value_string(&value, "<font kerning='1'>A</font><font kerning='0'>V</font>");
        expect(fvm_object_set(context, field, "htmlText", &value) == FVM_OK &&
            width(context, field) == (i == 0 ? 20 : 17), "mixed HTML kerning retains the insertion policy");
        fvm_value_string(&value, "<font face='eMbEdDeD fixture'><b>A</b></font>V");
        expect(fvm_object_set(context, field, "htmlText", &value) == FVM_OK &&
            width(context, field) == (i == 0 ? 17 : 20), "choose the bold HTML outline from each film's own catalog");
        fvm_value_boolean(&value, 0);
        expect(fvm_object_set(context, field, "embedFonts", &value) == FVM_OK && width(context, field) == 0,
            "device mode remains empty without its requested native family");
        fvm_value_boolean(&value, 1);
        expect(fvm_object_set(context, field, "embedFonts", &value) == FVM_OK &&
            width(context, field) == (i == 0 ? 17 : 20), "restore the scoped mixed faces after changing mode");
        fvm_value_string(&value, "<font kerning='1'>A</font><font kerning='0'>V</font>");
        expect(fvm_object_set(context, field, "htmlText", &value) == FVM_OK &&
            width(context, field) == (i == 0 ? 20 : 17), "restore the original regular layout for transfer");
    }
    unsigned char *wire = 0;
    size_t size = 0;
    FVM_Context *receiver = 0;
    expect(fvm_value_serialize(context, fields + 1, &wire, &size) == FVM_OK &&
        fvm_context_create(runtime, &receiver) == FVM_OK && fvm_standard_install(receiver) == FVM_OK &&
        fvm_standard_text_install(receiver) == FVM_OK &&
        fvm_value_deserialize(receiver, wire, size, &value) == FVM_OK && value.type == FVM_VALUE_OBJECT,
        "transfer the field and source catalog");
    fvm_serialized_free(wire);
    format(receiver, value.object, "missing family", "setTextFormat", true);
    expect(width(receiver, value.object) == 0, "an absent embedded family leaves an empty layout");
    format(receiver, value.object, "Embedded fixture", "setTextFormat", true);
    expect(width(receiver, value.object) == 15, "resolve kerning in the restored source catalog");
    fvm_context_destroy(receiver);
    fvm_context_destroy(context);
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


/* EN: Join Latin and Cyrillic glyphs from the actual embedded face at different sizes.
 * RU: Объединить латинский и кириллический глифы встроенного шрифта разных размеров. */
static void verify_html_sizes(FVM_Context *context, FVM_Object *root)
{
    FVM_Value field, value;
    expect(fvm_object_get(context, root, "caption", &field) == FVM_OK && field.type == FVM_VALUE_OBJECT,
        "resolve the placed field for its mixed-size edit");
    fvm_value_boolean(&value, 1);
    expect(fvm_object_set(context, field.object, "html", &value) == FVM_OK, "enable HTML in an authored field");
    fvm_value_string(&value, "A<font size='32'>\xd0\x96</font>");
    expect(fvm_object_set(context, field.object, "htmlText", &value) == FVM_OK && width(context, field.object) == 36,
        "shape the 12-pixel Latin and 24-pixel Cyrillic advances on one baseline");
}
#endif


#include "swf_shared_font_tests.inc"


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
        verify_html_sizes(context, root);
#else
        expect(placed == FVM_UNSUPPORTED, "explicitly report a missing dynamic text layout backend");
#endif
        fvm_context_destroy(context);

        verify_shared_font(runtime, tags[i]);
    }
#ifdef FVM_HAS_FONTS
    verify_script_scope(runtime, FVM_EXECUTION_INTERPRETER);
    verify_script_scope(runtime, FVM_EXECUTION_JIT);
#endif
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

/* Copyright (c) 2026 bhgv
 * EN: Verify that an authored device TextField is a live named instance after playback.
 * RU: Проверка живого именованного TextField после воспроизведения SWF.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "flashvm/swf.h"
#include "flashvm/standard_text.h"
#include "flashvm/input.h"
#include "flashvm/keyboard.h"
#include "flashvm/clip_actions.h"
#include "flashvm/serialization.h"
#ifdef FVM_HAS_FONTS
#include "fixtures/font_data.h"
#endif


/* EN: Fail with the violated field contract. / RU: Сообщить о нарушенном контракте поля. */
static void expect(bool ok, const char *description)
{
    if (!ok)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Author a named device field with optional binding, input, markup and password mode.
 * RU: Создать именованное поле с привязкой, вводом, разметкой и режимом пароля. */
static Bytes field_movie(bool variable, bool editable = false, bool html = false, bool password = false)
{
    Bytes field, tags, empty;
    u16(field, 3);
    Bits bounds;
    bounds.put(12, 5);
    bounds.put(10, 12);
    bounds.put(1010, 12);
    bounds.put(30, 12);
    bounds.put(430, 12);
    append(field, bounds.b);
    field.push_back((editable ? 0xa6 : 0xac) | (password ? 0x10 : 0));
    field.push_back(html ? 0x22 : 0x20);
    field.push_back(0x22);
    field.push_back(0x33);
    field.push_back(0x44);
    field.push_back(0xff);
    if (editable)
    {
        u16(field, 4);
    }
    field.push_back(0);
    u16(field, 20);
    u16(field, 40);
    u16(field, 20);
    u16(field, 0xffff);
    if (variable)
    {
        field.push_back('v');
    }
    field.push_back(0);
    text(field, html ? "<font color='#ff0000'><u>A</u></font><font color='#0000ff'>A</font>" : "AA");
    tag(tags, 37, field);
    tag(tags, 26, place(0x26, 1, 3, 0, 0, "caption"));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes movie_bytes = movie(tags, 1);
    movie_bytes[3] = 8;
    return movie_bytes;
}


#ifdef FVM_HAS_FONTS
/* EN: Create the first field in a movie that only has a host device font.
 * RU: Создать первое поле фильма, в котором доступен только системный шрифт хоста. */
static void verify_first_device_field(FVM_Runtime *runtime, unsigned char version)
{
    FVM_Context *context = 0;
    expect(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        fvm_standard_text_register_font(context, "Test default", fvm_test_font, sizeof(fvm_test_font), 0) == FVM_OK,
        "register only the device font before script can create a field");
    Bytes tags, empty;
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes swf = movie(tags, 1);
    swf[3] = version;
    FVM_Object *root = 0;
    expect(fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK,
        "open a movie without any authored fonts or text fields");
    FVM_Value args[6], field, format, value;
    fvm_value_string(&args[0], "deviceText");
    const double geometry[] = {2, 0, 0, 50, 50};
    for (unsigned int i = 0; i < 5; ++i)
    {
        fvm_value_number(&args[i + 1], geometry[i]);
    }
    expect(fvm_object_call(context, root, "createTextField", 6, args, &field) == FVM_OK &&
        field.type == FVM_VALUE_OBJECT, "create a named TextField before any authored field installs the class");
    fvm_value_boolean(&value, 1);
    expect(fvm_object_set(context, field.object, "html", &value) == FVM_OK &&
        fvm_object_call(context, field.object, "getNewTextFormat", 0, 0, &format) == FVM_OK,
        "read the insertion format after creating the first field");
    fvm_value_number(&value, 32);
    expect(fvm_object_set(context, format.object, "size", &value) == FVM_OK &&
        fvm_object_call(context, field.object, "setNewTextFormat", 1, &format, &value) == FVM_OK,
        "set the insertion size independently of current text");
    fvm_value_string(&value, "A<font size='+3'>A</font>A");
    expect(fvm_object_set(context, field.object, "htmlText", &value) == FVM_OK, "apply relative HTML size");
    fvm_value_number(&args[0], 1);
    expect(fvm_object_call(context, field.object, "getTextFormat", 1, args, &format) == FVM_OK &&
        fvm_object_get(context, format.object, "size", &value) == FVM_OK && value.type == FVM_VALUE_NUMBER &&
        value.number == (version == 7 ? 15 : 35), "use the measured version-specific HTML default size");
    fvm_context_destroy(context);
}


/* EN: Inspect and modify the instance through its authored parent binding.
 * RU: Прочитать и изменить экземпляр через имя в родительском клипе. */
static void verify_instance(FVM_Context *context, FVM_Object *root)
{
    FVM_Value text, value;
    expect(fvm_object_get(context, root, "caption", &text) == FVM_OK && text.type == FVM_VALUE_OBJECT,
        "placement publishes the named TextField");
    expect(fvm_object_get(context, text.object, "text", &value) == FVM_OK && value.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&value) == 2 && !std::memcmp(value.string, "AA", 2), "authored text");
    expect(fvm_object_get(context, text.object, "_x", &value) == FVM_OK && value.number == 0.5,
        "fractional twip offset");
    expect(fvm_object_get(context, text.object, "textColor", &value) == FVM_OK && value.number == 0x223344,
        "authored text color");
    FVM_Path *path = 0;
    expect(fvm_textfield_path(context, text.object, &path) == FVM_OK && fvm_path_count(path) != 0,
        "registered device font supplies real glyph contours");
    fvm_path_destroy(path);
    fvm_value_string(&value, "A");
    expect(fvm_object_set(context, text.object, "text", &value) == FVM_OK, "script can update read-only field");
    expect(fvm_object_get(context, text.object, "length", &value) == FVM_OK && value.number == 1,
        "updated text is visible through the normal instance methods");
}


/* EN: Check attached depths and remove only a script-created TextField.
 * RU: Проверить глубины и удалить только TextField, созданный скриптом. */
static void verify_field_scene(FVM_Context *context, FVM_Object *root)
{
    FVM_Value caption, out;
    expect(fvm_object_get(context, root, "caption", &caption) == FVM_OK && caption.type == FVM_VALUE_OBJECT &&
        fvm_object_call(context, caption.object, "getDepth", 0, 0, &out) == FVM_OK &&
        out.type == FVM_VALUE_NUMBER && out.number == 1 - 16384, "read the authored TextField depth");
    expect(fvm_object_call(context, caption.object, "removeTextField", 0, 0, &out) == FVM_OK &&
        fvm_object_get(context, root, "caption", &out) == FVM_OK &&
        out.type == FVM_VALUE_OBJECT && out.object == caption.object, "keep an authored TextField");

    FVM_Value args[6];
    fvm_value_string(&args[0], "overlay");
    fvm_value_number(&args[1], 6);
    fvm_value_number(&args[2], 0);
    fvm_value_number(&args[3], 0);
    fvm_value_number(&args[4], 40);
    fvm_value_number(&args[5], 20);
    expect(fvm_object_call(context, root, "createTextField", 6, args, &out) == FVM_OK &&
        out.type == FVM_VALUE_OBJECT, "create a dynamic TextField");
    FVM_Object *field = out.object;
    expect(fvm_gc_pin(context, field) == FVM_OK &&
        fvm_object_call(context, field, "getDepth", 0, 0, &out) == FVM_OK &&
        out.type == FVM_VALUE_NUMBER && out.number == 6, "read a dynamic TextField depth");
    expect(fvm_object_call(context, field, "removeTextField", 0, 0, &out) == FVM_OK &&
        fvm_object_get(context, root, "overlay", &out) == FVM_OK &&
        out.type == FVM_VALUE_UNDEFINED, "remove the public field binding with its depth");
    expect(fvm_object_call(context, field, "getDepth", 0, 0, &out) == FVM_OK &&
        out.type == FVM_VALUE_UNDEFINED &&
        fvm_object_call(context, field, "removeTextField", 0, 0, &out) == FVM_OK,
        "handle a detached field and repeated removal");
    fvm_gc_unpin(context, field);

    fvm_value_string(&args[0], "underlay");
    fvm_value_number(&args[1], -5);
    expect(fvm_object_call(context, root, "createTextField", 6, args, &out) == FVM_OK &&
        out.type == FVM_VALUE_OBJECT, "create a dynamic TextField at a negative depth");
    field = out.object;
    expect(fvm_object_call(context, field, "getDepth", 0, 0, &out) == FVM_OK &&
        out.type == FVM_VALUE_NUMBER && out.number == -5 &&
        fvm_object_call(context, field, "removeTextField", 0, 0, &out) == FVM_OK &&
        fvm_object_get(context, root, "underlay", &out) == FVM_OK &&
        out.type == FVM_VALUE_OBJECT && out.object == field, "keep a TextField at a negative depth");
}


/* EN: Check whether rasterized text carries the installed green filter.
 * RU: Проверить зелёный эффект на растровом тексте. */
static void verify_glow(FVM_Context *context, FVM_Object *root, bool active)
{
    unsigned char rgba[60 * 25 * 4] = {0};
    FVM_RasterSurface surface = {rgba, 60, 25, 60 * 4};
    const FVM_Result rendered = fvm_movieclip_render(context, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (rendered == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    expect(rendered == FVM_OK, "render TextField filters");
    bool green = false;
    for (size_t i = 0; i < sizeof(rgba); i += 4)
    {
        green = green || (rgba[i + 3] && rgba[i + 1] > rgba[i] && rgba[i + 1] > rgba[i + 2]);
    }
    expect(green == active, "apply or clear the retained green text effect");
}


/* [GC:] EN: Assign a native filter to the public field and verify its pixels after graph transport.
 * RU: Назначить нативный фильтр открытому полю и проверить пиксели после переноса графа. */
static void verify_filters(FVM_Runtime *runtime, FVM_Context *context, FVM_Object *root)
{
    FVM_Value field, array, glow;
    expect(fvm_object_get(context, root, "caption", &field) == FVM_OK && field.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, field.object, "filters", &array) == FVM_OK && array.type == FVM_VALUE_OBJECT,
        "read the field's initial filter Array");
    FVM_Value green, copy;
    FVM_Object *filter = 0;
    fvm_value_number(&green, 0x00ff00);
    expect(fvm_construct(context, "flash.filters.GlowFilter", 1, &green, &filter) == FVM_OK, "construct glow");
    fvm_value_undefined(&glow);
    glow.type = FVM_VALUE_OBJECT;
    glow.object = filter;
    expect(fvm_object_set(context, array.object, "0", &glow) == FVM_OK &&
        fvm_object_set(context, field.object, "filters", &array) == FVM_OK &&
        fvm_object_get(context, field.object, "filters", &array) == FVM_OK &&
        fvm_object_get(context, array.object, "0", &copy) == FVM_OK && copy.type == FVM_VALUE_OBJECT &&
        copy.object != filter, "read the field's independent filter copy");
    verify_glow(context, root, true);

    FVM_Value scene;
    fvm_value_undefined(&scene);
    scene.type = FVM_VALUE_OBJECT;
    scene.object = root;
    unsigned char *wire = 0;
    size_t size = 0;
    expect(fvm_value_serialize(context, &scene, &wire, &size) == FVM_OK, "serialize a filtered field's scene");
    FVM_Context *receiver = 0;
    expect(fvm_context_create(runtime, &receiver) == FVM_OK && fvm_standard_install(receiver) == FVM_OK &&
        fvm_standard_text_install(receiver) == FVM_OK &&
        fvm_value_deserialize(receiver, wire, size, &scene) == FVM_OK && scene.type == FVM_VALUE_OBJECT,
        "restore the filtered field");
    fvm_serialized_free(wire);
    verify_glow(receiver, scene.object, true);
    fvm_context_destroy(receiver);

    FVM_Object *empty = 0;
    expect(fvm_construct(context, "Array", 0, 0, &empty) == FVM_OK, "create a replacement filter list");
    array.object = empty;
    expect(fvm_object_set(context, field.object, "filters", &array) == FVM_OK, "clear TextField filters");
    verify_glow(context, root, false);
}
#endif


#ifdef FVM_HAS_FONTS
/* EN: Confirm a String property by its complete counted UTF-8 bytes.
 * RU: Сверить весь UTF-8 строки свойства по её длине. */
static void expect_text(FVM_Context *context, FVM_Object *object, const char *property, const char *wanted)
{
    FVM_Value value;
    const FVM_Result result = fvm_object_get(context, object, property, &value);
    const bool match = result == FVM_OK && value.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&value) == std::strlen(wanted) && !std::memcmp(value.string, wanted, std::strlen(wanted));
    if (!match)
    {
        std::fprintf(stderr, "%s expected [%s], got [%s] with result %d\n", property, wanted,
            result == FVM_OK && value.type == FVM_VALUE_STRING ? value.string : "", result);
    }
    expect(match, property);
}


/* EN: Open the authored HTML or plain field, optionally masked, and focus by clicking.
 * RU: Открыть авторское поле с разметкой или без неё, при необходимости скрыть ввод и дать фокус щелчком. */
static FVM_Object *input_field(FVM_Context *context, bool html, FVM_Object *&root, bool password = false)
{
    const Bytes swf = field_movie(!html, true, html, password);
    expect(fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK, "load editable SWF");
    expect(fvm_swf_root(context, &root) == FVM_OK && fvm_movieclip_advance(context, root, 1) == FVM_OK,
        "place editable field");
    FVM_Value field;
    expect(fvm_object_get(context, root, "caption", &field) == FVM_OK && field.type == FVM_VALUE_OBJECT, "editable binding");
    expect(fvm_input_set_pointer(context, 6, 8) == FVM_OK &&
        fvm_movieclip_dispatch_input(context, root, FVM_CLIP_EVENT_MOUSE_DOWN) == FVM_OK &&
        fvm_movieclip_dispatch_input(context, root, FVM_CLIP_EVENT_MOUSE_UP) == FVM_OK, "focus by clicking");
    int accepts = 0;
    expect(fvm_input_accepts_text(context, &accepts) == FVM_OK && accepts, "accept committed input");
    return field.object;
}


/* EN: Exercise typing, UTF-16 boundaries, limits and bidirectional binding.
 * RU: Проверить ввод, границы UTF-16, ограничения и двустороннюю связь. */
static void verify_edit(FVM_Context *context)
{
    FVM_Object *root = 0;
    FVM_Object *field = input_field(context, false, root);
    expect_text(context, root, "v", "AA");
    FVM_Value value;
    fvm_value_string(&value, "A");
    expect(fvm_object_set(context, root, "v", &value) == FVM_OK, "change bound AVM1 variable");
    expect_text(context, field, "text", "A");
    expect(fvm_movieclip_dispatch_key_press(context, root, FVM_CLIP_KEY_END) == FVM_OK, "move caret to end");
    const char unicode[] = "\xf0\x9f\x98\x80" "AA";
    expect(fvm_input_dispatch_text(context, unicode, sizeof(unicode) - 1) == FVM_OK, "insert within maxChars");
    expect_text(context, field, "text", "A\xf0\x9f\x98\x80" "A");
    expect_text(context, root, "v", "A\xf0\x9f\x98\x80" "A");
    expect(fvm_movieclip_dispatch_key_press(context, root, FVM_CLIP_KEY_LEFT) == FVM_OK &&
        fvm_movieclip_dispatch_key_press(context, root, FVM_CLIP_KEY_BACKSPACE) == FVM_OK, "delete a whole emoji");
    expect_text(context, field, "text", "AA");
    expect_text(context, root, "v", "AA");
}


/* EN: Use a SWF password field to test logical text, masked metrics and the input grammar.
 * RU: Проверить исходный текст, метрики маски и правила ввода на поле пароля из SWF. */
static void verify_password(FVM_Runtime *runtime, FVM_Context *context)
{
    FVM_Object *root = 0;
    FVM_Object *field = input_field(context, false, root, true);
    FVM_Value value, measured;
    expect(fvm_object_get(context, field, "password", &value) == FVM_OK && value.type == FVM_VALUE_BOOLEAN &&
        value.boolean, "authored password flag");
    expect_text(context, field, "text", "AA");
    expect(fvm_object_get(context, field, "textWidth", &measured) == FVM_OK && measured.type == FVM_VALUE_NUMBER,
        "measure the masked display");
    fvm_value_boolean(&value, 0);
    expect(fvm_object_set(context, field, "password", &value) == FVM_OK, "disable masking");
    fvm_value_string(&value, "**");
    expect(fvm_object_set(context, field, "text", &value) == FVM_OK, "set the literal mask glyphs");
    expect(fvm_object_get(context, field, "textWidth", &value) == FVM_OK && value.number == measured.number,
        "masked field measures asterisks");
    fvm_value_string(&value, "A-Z^Q\\-");
    expect(fvm_object_set(context, field, "restrict", &value) == FVM_OK, "set the input character classes");
    fvm_value_string(&value, "");
    expect(fvm_object_set(context, field, "text", &value) == FVM_OK, "clear programmatically");
    expect(fvm_input_dispatch_text(context, "A-BQz", 5) == FVM_OK, "filter committed input");
    expect_text(context, field, "text", "AB");
    fvm_value_string(&value, "Q-z");
    expect(fvm_object_set(context, field, "text", &value) == FVM_OK, "allow script to set excluded text");
    fvm_value_boolean(&value, 1);
    expect(fvm_object_set(context, field, "password", &value) == FVM_OK &&
        fvm_object_set(context, field, "autoSize", &value) == FVM_OK, "fit masked display");
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = root;
    unsigned char *wire = 0;
    size_t size = 0;
    expect(fvm_value_serialize(context, &value, &wire, &size) == FVM_OK, "serialize masked field");
    FVM_Context *receiver = 0;
    expect(fvm_context_create(runtime, &receiver) == FVM_OK && fvm_standard_install(receiver) == FVM_OK &&
        fvm_standard_text_install(receiver) == FVM_OK, "initialize masked field receiver");
    expect(fvm_value_deserialize(receiver, wire, size, &value) == FVM_OK && value.type == FVM_VALUE_OBJECT,
        "restore masked metrics and accessors");
    fvm_serialized_free(wire);
    FVM_Value restored;
    expect(fvm_object_get(receiver, value.object, "caption", &restored) == FVM_OK && restored.type == FVM_VALUE_OBJECT &&
        fvm_object_get(receiver, restored.object, "password", &value) == FVM_OK && value.boolean,
        "restore password flag");
    expect_text(receiver, restored.object, "text", "Q-z");
    expect_text(receiver, restored.object, "restrict", "A-Z^Q\\-");
    fvm_context_destroy(receiver);
}


/* EN: Verify that both authored colors paint and survive editing a neighboring span.
 * RU: Проверить отрисовку обоих цветов и сохранение при правке соседнего диапазона. */
static void verify_html(FVM_Runtime *runtime, FVM_Context *context)
{
    FVM_Object *root = 0;
    FVM_Object *field = input_field(context, true, root);
    expect_text(context, field, "text", "AA");
    FVM_Value index, format, property;
    fvm_value_number(&index, 0);
    expect(fvm_object_call(context, field, "getTextFormat", 1, &index, &format) == FVM_OK &&
        format.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, format.object, "color", &property) == FVM_OK &&
        property.type == FVM_VALUE_NUMBER && property.number == 0xff0000 &&
        fvm_object_get(context, format.object, "underline", &property) == FVM_OK &&
        property.type == FVM_VALUE_BOOLEAN && property.boolean,
        "read the first character's HTML format");
    expect(fvm_object_call(context, field, "getTextFormat", 0, 0, &format) == FVM_OK &&
        format.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, format.object, "color", &property) == FVM_OK && property.type == FVM_VALUE_NULL &&
        fvm_object_get(context, format.object, "underline", &property) == FVM_OK && property.type == FVM_VALUE_NULL,
        "whole-field read marks varying HTML styles as mixed");
    expect(fvm_movieclip_dispatch_key_press(context, root, FVM_CLIP_KEY_END) == FVM_OK &&
        fvm_input_dispatch_text(context, "A", 1) == FVM_OK, "edit a colored field");
    expect_text(context, field, "text", "AAA");
    expect_text(context, field, "htmlText", "<font color=\"#ff0000\"><u>A</u></font><font color=\"#0000ff\">AA</font>");
    FVM_Value value;
    fvm_value_boolean(&value, 1);
    expect(fvm_object_set(context, field, "condenseWhite", &value) == FVM_OK, "persist the whitespace policy");
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = root;
    unsigned char *wire = 0;
    size_t size = 0;
    expect(fvm_value_serialize(context, &value, &wire, &size) == FVM_OK, "serialize a colored field on its timeline");
    FVM_Context *receiver = 0;
    expect(fvm_context_create(runtime, &receiver) == FVM_OK && fvm_standard_install(receiver) == FVM_OK &&
        fvm_standard_text_install(receiver) == FVM_OK && fvm_standard_selection_install(receiver) == FVM_OK,
        "create receiver");
    expect(fvm_value_deserialize(receiver, wire, size, &value) == FVM_OK && value.type == FVM_VALUE_OBJECT,
        "restore text scene");
    fvm_serialized_free(wire);
    root = value.object;
    expect(fvm_gc_pin(receiver, root) == FVM_OK && fvm_gc_collect(receiver, 0) == FVM_OK, "retain text scene");
    FVM_Value selection, caption, accepted;
    expect(fvm_object_get(receiver, root, "caption", &caption) == FVM_OK && caption.type == FVM_VALUE_OBJECT &&
        fvm_get_global(receiver, "Selection", &selection) == FVM_OK && selection.type == FVM_VALUE_OBJECT,
        "restore the field and the receiver's Selection namespace");
    expect(fvm_object_get(receiver, caption.object, "condenseWhite", &accepted) == FVM_OK &&
        accepted.type == FVM_VALUE_BOOLEAN && accepted.boolean, "preserve the HTML whitespace mode in graph transfer");
    expect(fvm_object_call(receiver, selection.object, "setFocus", 1, &caption, &accepted) == FVM_OK &&
        accepted.type == FVM_VALUE_BOOLEAN && accepted.boolean, "focus a restored TextField from script");
    expect(fvm_movieclip_dispatch_key_press(receiver, root, FVM_CLIP_KEY_END) == FVM_OK &&
        fvm_input_dispatch_text(receiver, "A", 1) == FVM_OK, "edit after graph transfer");
    expect_text(receiver, caption.object, "htmlText",
        "<font color=\"#ff0000\"><u>A</u></font><font color=\"#0000ff\">AAA</font>");

    unsigned char rgba[60 * 25 * 4] = {0};
    FVM_RasterSurface surface = {rgba, 60, 25, 60 * 4};
    const FVM_Result rendered = fvm_movieclip_render(receiver, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (rendered == FVM_UNSUPPORTED)
    {
        fvm_context_destroy(receiver);
        return;
    }
#endif
    expect(rendered == FVM_OK, "render HTML fragments");
    bool red = false;
    bool blue = false;
    for (size_t i = 0; i < sizeof(rgba); i += 4)
    {
        red = red || (rgba[i] > 200 && !rgba[i + 2] && rgba[i + 3] > 40);
        blue = blue || (rgba[i + 2] > 200 && !rgba[i] && rgba[i + 3] > 40);
    }
    expect(red && blue, "paint both HTML colors");
    fvm_value_string(&value, "<font color='#ff0000'>A</font><font color='#0000ff'>AAA</font>");
    expect(fvm_object_set(receiver, caption.object, "htmlText", &value) == FVM_OK, "remove one HTML decoration");
    unsigned char normal[sizeof(rgba)] = {0};
    surface.pixels = normal;
    expect(fvm_movieclip_render(receiver, root, &surface) == FVM_OK, "render the same glyphs without underline");
    bool decoration = false;
    for (size_t i = 0; i < sizeof(rgba); i += 4)
    {
        const bool changed = rgba[i + 3] > normal[i + 3] && rgba[i] > 200 && !rgba[i + 2];
        decoration = decoration || changed;
        if (rgba[i + 2] > 200 && !rgba[i])
        {
            expect(std::memcmp(rgba + i, normal + i, 4) == 0, "neighboring blue glyphs are unchanged");
        }
    }
    expect(decoration, "underline paints in the marked range's color");
    fvm_context_destroy(receiver);
}


/* EN: Check versioned whitespace at the actual SWF TextField setter.
 * RU: Проверить версионное сжатие пробелов через свойство TextField в SWF. */
static void verify_html_whitespace(FVM_Context *context)
{
    for (unsigned version = 7; version <= 8; ++version)
    {
        Bytes swf = field_movie(false, true, true);
        swf[3] = static_cast<unsigned char>(version);
        expect(fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK, "open a versioned HTML field");
        FVM_Object *root = 0;
        FVM_Value field, value, actual;
        expect(fvm_swf_root(context, &root) == FVM_OK && fvm_movieclip_advance(context, root, 1) == FVM_OK &&
            fvm_object_get(context, root, "caption", &field) == FVM_OK && field.type == FVM_VALUE_OBJECT,
            "place a versioned HTML field");
        expect(fvm_object_get(context, field.object, "condenseWhite", &actual) == FVM_OK &&
            actual.type == FVM_VALUE_BOOLEAN && !actual.boolean, "default preserves whitespace");
        fvm_value_number(&value, 1);
        expect(fvm_object_set(context, field.object, "condenseWhite", &value) == FVM_OK &&
            fvm_object_get(context, field.object, "condenseWhite", &actual) == FVM_OK &&
            actual.type == FVM_VALUE_BOOLEAN && actual.boolean, "coerce the whitespace policy to Boolean");
        fvm_value_string(&value, "  A  <u> \t B </u>   C <br>  D  ");
        expect(fvm_object_set(context, field.object, "htmlText", &value) == FVM_OK, "condense across nested tags");
        expect_text(context, field.object, "text", version == 7 ? " A  B  C \n D " : "A B C \nD ");
        fvm_value_string(&value, "A &nbsp; &#32;  B");
        expect(fvm_object_set(context, field.object, "htmlText", &value) == FVM_OK, "retain entity spaces");
        expect_text(context, field.object, "text", "A \xc2\xa0   B");
        fvm_value_string(&value, " \t \n \r ");
        expect(fvm_object_set(context, field.object, "htmlText", &value) == FVM_OK, "condense an empty text node");
        expect_text(context, field.object, "text", "");
        fvm_value_boolean(&value, 0);
        expect(fvm_object_set(context, field.object, "html", &value) == FVM_OK, "disable HTML interpretation");
        fvm_value_string(&value, "<u>  A </u> B  ");
        expect(fvm_object_set(context, field.object, "htmlText", &value) == FVM_OK, "assign literal htmlText");
        expect_text(context, field.object, "text", value.string);
        expect_text(context, field.object, "htmlText", value.string);
    }
}
#endif


/* EN: Run the native timeline with and without a device-font profile.
 * RU: Проверить шкалу с системным шрифтом и в переносимом профиле. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK, "config");
    expect(fvm_runtime_create(&config, &runtime) == FVM_OK, "runtime");
#ifdef FVM_HAS_FONTS
    verify_first_device_field(runtime, 7);
    verify_first_device_field(runtime, 8);
#endif
    expect(fvm_context_create(runtime, &context) == FVM_OK, "context");
    expect(fvm_standard_install(context) == FVM_OK, "standard objects");
#ifdef FVM_HAS_FONTS
    expect(fvm_standard_text_register_font(context, "Test default", fvm_test_font, sizeof(fvm_test_font), 0) ==
        FVM_OK, "register device font");
#endif
    Bytes bytes = field_movie(false);
    expect(fvm_load_memory(context, bytes.begin(), bytes.size()) == FVM_OK, "load authoring fields");
    FVM_Object *root = 0;
    expect(fvm_swf_root(context, &root) == FVM_OK && root, "import the text template");
    FVM_Result placed = fvm_movieclip_advance(context, root, 1);
#ifdef FVM_HAS_FONTS
    expect(placed == FVM_OK, "instantiate device text on first frame");
    verify_instance(context, root);
    verify_field_scene(context, root);
    verify_filters(runtime, context, root);
#else
    expect(placed == FVM_UNSUPPORTED, "device-font creation requires a font backend");
#endif
#ifdef FVM_HAS_FONTS
    verify_edit(context);
    verify_password(runtime, context);
    verify_html(runtime, context);
    verify_html_whitespace(context);
#endif
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

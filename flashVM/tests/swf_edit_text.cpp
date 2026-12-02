/* Copyright (c) 2026 bhgv
 * EN: Verify that an authored device TextField is a live named instance after playback.
 * RU: Проверка живого именованного TextField после воспроизведения SWF.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "flashvm/swf.h"
#include "flashvm/standard_text.h"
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


/* EN: Author a named, plain read-only device field with optional unsupported variable binding.
 * RU: Создать именованное поле без пользовательского ввода с необязательной привязкой переменной. */
static Bytes field_movie(bool variable)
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
    field.push_back(0xac);
    field.push_back(0x20);
    field.push_back(0x22);
    field.push_back(0x33);
    field.push_back(0x44);
    field.push_back(0xff);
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
    const char contents[] = "AA";
    for (size_t i = 0; i < sizeof(contents); ++i)
    {
        field.push_back((unsigned char)contents[i]);
    }
    tag(tags, 37, field);
    tag(tags, 26, place(0x26, 1, 3, 0, 0, "caption"));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes movie_bytes = movie(tags, 1);
    movie_bytes[3] = 8;
    return movie_bytes;
}


#ifdef FVM_HAS_FONTS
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
#else
    expect(placed == FVM_UNSUPPORTED, "device-font creation requires a font backend");
#endif
    bytes = field_movie(true);
    FVM_Object *unsupported = root;
    expect(fvm_movieclip_load_swf(context, bytes.begin(), bytes.size(), "unsupported", &unsupported) ==
        FVM_UNSUPPORTED && !unsupported, "bound variables remain explicit unsupported fields");
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

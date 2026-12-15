/* Copyright (c) 2026 bhgv
 * EN: Run shared SWF dictionaries through the stock importer and stage renderer.
 * RU: Проверка внешних словарей SWF через штатный импорт и отрисовку сцены.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "flashvm/swf.h"
#include "flashvm/execution.h"
#include "flashvm/execution_mode.h"
#include "avm2_fixture.hpp"
#include "swf_import_class_fixture.hpp"
#include "../src/swf/button.hpp"
#include "../src/swf/format_constants.h"
#include "../src/swf/text_tags.h"

namespace
{


/* EN: Stop on the first failing library invariant. / RU: Остановиться при нарушении контракта библиотеки. */
void expect(bool passed, const char *message)
{
    if (!passed)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, message);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Add a versioned import for the single requested linkage named tile.
 * RU: Добавить версионный импорт единственного символа tile. */
void import_tag(Bytes &tags, const char *reference, unsigned int id, bool extended)
{
    Bytes record;
    text(record, reference);
    if (extended)
    {
        record.push_back(1);
        record.push_back(0);
    }
    u16(record, 1);
    u16(record, id);
    text(record, "tile");
    tag(tags, extended ? FVM_SWF_TAG_IMPORT_ASSETS2 : FVM_SWF_TAG_IMPORT_ASSETS, record);
}


/* EN: Publish the supplied local character as tile. / RU: Опубликовать локальный символ id под именем tile. */
void export_tag(Bytes &tags, unsigned int id)
{
    Bytes linkage;
    u16(linkage, 1);
    u16(linkage, id);
    text(linkage, "tile");
    tag(tags, FVM_SWF_TAG_EXPORT_ASSETS, linkage);
}


/* EN: Append a DoABC block with an empty name and the given initialization flag.
 * RU: Добавить блок DoABC с пустым именем и заданным флагом инициализации. */
void abc_tag(Bytes &tags, const avm2_test::Bytes &abc, bool lazy)
{
    Bytes payload(5);
    payload[0] = lazy ? 1 : 0;
    for (size_t i = 0; i < abc.size(); ++i)
    {
        payload.push_back(abc[i]);
    }
    tag(tags, FVM_SWF_TAG_DO_ABC, payload);
}


/* EN: Select AS3 and add an eager script which reports text when executed.
 * RU: Выбрать AS3 и добавить скрипт, который выводит text при выполнении. */
void as3_tags(Bytes &tags, const char *label)
{
    Bytes attrs(4);
    attrs[0] = FVM_SWF_FILE_ATTRIBUTES_AS3;
    tag(tags, FVM_SWF_TAG_FILE_ATTRIBUTES, attrs);

    const unsigned char pools[] = {16, 0, 46, 0, 1, 1, 1, 3};
    avm2_test::Bytes abc(pools, pools + sizeof(pools));
    avm2_test::string(abc, "trace");
    avm2_test::string(abc, label);
    const unsigned char declarations[] = {
        2, 0x16, 0, 1, 2, 0x07, 1, 1, /* Package namespace and trace QName. */
        1, 0, 0, 0, 0,                   /* Initializer signature. */
        0, 0, 1, 0, 0, 1                /* One script and one method body. */
    };
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    const unsigned char code[] = {0xd0, 0x30, 0x5d, 1, 0x2c, 2, 0x4f, 1, 1, 0x47};
    avm2_test::body(abc, 0, 2, 1, 0, 1, code, sizeof(code));
    abc_tag(tags, abc, false);
}


/* EN: Return a library exporting a one-frame sprite with visible vector artwork.
 * RU: Вернуть библиотеку с экспортом однокадрового спрайта и видимой векторной фигурой. */
Bytes library_movie(bool avm2 = false, bool actionful = false)
{
    Bytes tags, sprite, empty;
    if (avm2)
    {
        as3_tags(tags, "asset library script");
    }
    tag(tags, FVM_SWF_TAG_DEFINE_SHAPE3, shape(1, FVM_SWF_TAG_DEFINE_SHAPE3));
    u16(sprite, 2);
    u16(sprite, 1);
    tag(sprite, FVM_SWF_TAG_PLACE_OBJECT2, place(6, 1, 1, 0, 0));
    if (actionful)
    {
        tag(sprite, FVM_SWF_TAG_DO_ACTION, action(123));
    }
    tag(sprite, FVM_SWF_TAG_SHOW_FRAME, empty);
    tag(sprite, FVM_SWF_TAG_END, empty);
    tag(tags, FVM_SWF_TAG_DEFINE_SPRITE, sprite);
    export_tag(tags, 2);
    tag(tags, FVM_SWF_TAG_SHOW_FRAME, empty);
    tag(tags, FVM_SWF_TAG_END, empty);
    Bytes result = movie(tags, 1);
    if (avm2)
    {
        result[3] = FVM_SWF_VERSION_9;
    }
    return result;
}


/* EN: Encode a root importing the same sprite twice with different local IDs.
 * RU: Закодировать корень с двумя импортами одного спрайта под разными ID. */
Bytes importing_movie(const char *reference, bool extended, bool avm2 = false)
{
    Bytes tags, empty;
    if (avm2)
    {
        as3_tags(tags, "importer");
    }
    import_tag(tags, reference, 5, extended);
    import_tag(tags, reference, 8, extended);
    tag(tags, FVM_SWF_TAG_PLACE_OBJECT2, place(38, 1, 5, 0, 0, "first"));
    tag(tags, FVM_SWF_TAG_PLACE_OBJECT2, place(38, 2, 8, 640, 0, "second"));
    tag(tags, FVM_SWF_TAG_SHOW_FRAME, empty);
    tag(tags, FVM_SWF_TAG_END, empty);
    Bytes result = movie(tags, 1);
    result[3] = avm2 ? FVM_SWF_VERSION_9 : extended ? FVM_SWF_VERSION_8 : FVM_SWF_VERSION_5;
    return result;
}


/* EN: Re-export one nested art reference with a different local character ID.
 * RU: Повторно экспортировать графику с другим локальным идентификатором. */
Bytes reexporting_movie(bool avm2)
{
    Bytes tags, empty;
    if (avm2)
    {
        as3_tags(tags, "re-exporting library script");
    }
    import_tag(tags, "artwork.swf", 12, true);
    export_tag(tags, 12);
    tag(tags, FVM_SWF_TAG_SHOW_FRAME, empty);
    tag(tags, FVM_SWF_TAG_END, empty);
    Bytes result = movie(tags, 1);
    if (avm2)
    {
        result[3] = FVM_SWF_VERSION_9;
    }
    return result;
}


/* EN: Keep data and ownership evidence for the in-memory reader.
 * RU: Хранить данные и счётчики владения у тестового источника. */
struct Reader
{
    Bytes middle;       /* Re-exporting movie, resolved relative to the top-level file. */
    Bytes artwork;      /* Library holding the original sprite. */
    unsigned opened;    /* Calls that returned a borrowed source. */
    unsigned released;  /* Releases of the borrowed sources. */
};


/* EN: Count release of a source lease. / RU: Учесть освобождение источника. */
void release(void *raw)
{
    ++static_cast<Reader *>(raw)->released;
}


/* EN: Resolve two known import origins and one intentional cycle under base.
 * RU: Разрешить два известных источника и один намеренный цикл относительно base. */
FVM_Result resolve(const char *base, const char *reference, FVM_SWFLibrarySource *out, void *raw)
{
    Reader &reader = *static_cast<Reader *>(raw);
    const Bytes *bytes = 0;
    if (!std::strcmp(base, "/project/main.swf") && !std::strcmp(reference, "assets/middle.swf"))
    {
        bytes = &reader.middle;
        out->location = "/project/assets/middle.swf";
    }
    else if (!std::strcmp(base, "/project/assets/middle.swf") && !std::strcmp(reference, "artwork.swf"))
    {
        bytes = &reader.artwork;
        out->location = "/project/assets/artwork.swf";
    }
    else if (!std::strcmp(base, "/project/main.swf") && !std::strcmp(reference, "./main.swf"))
    {
        bytes = &reader.middle;
        out->location = "/project/main.swf";
    }
    if (!bytes)
    {
        return FVM_NOT_FOUND;
    }
    ++reader.opened;
    out->bytes = bytes->begin();
    out->size = bytes->size();
    out->release = release;
    out->release_userdata = raw;
    return FVM_OK;
}


/* EN: Verify both aliases loaded and play in the original source's library scope.
 * RU: Проверить оба локальных символа и их выполнение в исходной библиотеке. */
void verify(FVM_Context *context, Reader &reader, bool extended, bool avm2 = false)
{
    const Bytes input = importing_movie("assets/middle.swf", extended, avm2);
    const unsigned previous = reader.opened;
    FVM_Object *root = 0;
    expect(fvm_load_memory(context, input.begin(), input.size()) == FVM_OK, "load importer");
    expect(fvm_swf_root(context, &root) == FVM_OK && root, "resolve both import tags");
    expect(reader.opened == previous + 2 && reader.released == reader.opened, "resolve and release each source once");
    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "play imported sprites");
    FVM_Value first, second, source;
    expect(fvm_object_get(context, root, "first", &first) == FVM_OK && first.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, root, "second", &second) == FVM_OK && second.type == FVM_VALUE_OBJECT &&
        first.object != second.object, "create independent imported instances");
    expect(fvm_movieclip_get_source(context, second.object, &source) == FVM_OK && source.type == FVM_VALUE_STRING &&
        !std::strcmp(source.string, "/project/assets/artwork.swf"), "retain original library provenance");
    FVM_Value hit;
    expect(fvm_exec_clip_hit_point(context, second.object, 40, 8, 1, &hit) == FVM_OK && hit.boolean,
        "imported sprite owns its original vector dictionary");
    expect(fvm_gc_collect(context, 0) == FVM_OK, "collect with active aliases");
    unsigned char rgba[48 * 16 * 4] = {0};
    FVM_RasterSurface surface = {rgba, 48, 16, 48 * 4};
    const FVM_Result rendered = fvm_movieclip_render(context, root, &surface);
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    const unsigned char red[] = {255, 0, 0, 255};
    expect(rendered == FVM_OK && !std::memcmp(rgba + (8 * 48 + 8) * 4, red, sizeof(red)) &&
        !std::memcmp(rgba + (8 * 48 + 40) * 4, red, sizeof(red)), "render both original art instances");
#else
    expect(rendered == FVM_UNSUPPORTED, "allow a build without rasterization");
#endif
}


/* EN: Receive one ActionScript trace line for the current SWF 9 playback.
 * RU: Сохранить строку trace текущего воспроизведения SWF 9. */
FVM_Result capture(FVM_Context *, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *state)
{
    if (argc != 1 || argv[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    std::vector<std::string> &lines = *static_cast<std::vector<std::string> *>(state);
    lines.push_back(std::string(argv->string, fvm_value_string_size(argv)));
    return FVM_OK;
}


/* EN: Cover AVM2 import, AS3-free instantiation and invalid dependency graphs.
 * RU: Проверить импорт AVM2, создание без исполнения AS3 библиотек и ошибки зависимостей. */
void verify_avm2(FVM_Context *context, Reader &reader, FVM_ExecutionMode mode)
{
    reader.artwork = library_movie(true);
    reader.middle = reexporting_movie(true);
    FVM_Object *root = 0;
    std::vector<std::string> lines;
    expect(fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, capture, &lines, 0) == FVM_OK, "install the AVM2 trace");
    expect(fvm_load_memory(context, reader.artwork.begin(), reader.artwork.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_OK && fvm_movieclip_advance(context, root, 1) == FVM_OK &&
        lines.size() == 1 && lines[0] == "asset library script", "verify the provider's script can run standalone");
    lines.clear();
    verify(context, reader, true, true);
    expect(lines.size() == 1 && lines[0] == "importer", "only the importing movie runs its scripts");
    reader.artwork = library_movie();
    verify(context, reader, true, true);
    expect(lines.size() == 2 && lines[1] == "importer", "allow older artwork with no scripts");

    reader.artwork = library_movie(false, true);
    const Bytes actionful = importing_movie("assets/middle.swf", true, true);
    expect(fvm_load_memory(context, actionful.begin(), actionful.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_UNSUPPORTED && !root && reader.opened == reader.released,
        "reject inherited AVM1 actions and release library leases");
    const Bytes missing = importing_movie("missing.swf", true, true);
    expect(fvm_load_memory(context, missing.begin(), missing.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_NOT_FOUND && !root, "reject a missing provider");
    const Bytes recursive = importing_movie("./main.swf", true, true);
    expect(fvm_load_memory(context, recursive.begin(), recursive.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_INVALID_ARGUMENT && !root && reader.opened == reader.released,
        "reject a recursive canonical origin in AVM2");
    expect(fvm_avm1_set_trace_rooted(context, 0, 0, 0) == FVM_OK, "remove the trace while state is live");
}


enum LinkedArt
{
    SpriteArt, /* Two-frame artwork with a nested character whose ID matches the import alias. */
    ButtonArt, /* The same shape for all four native button states. */
    FontArt    /* One embedded square glyph named A. */
};


/* EN: Make a DefineFont2 record for a one-glyph embedded face.
 * RU: Собрать запись DefineFont2 для встроенного шрифта с одним глифом. */
Bytes linked_font()
{
    Bits glyph;
    glyph.put(1, 4);
    glyph.put(0, 4);
    glyph.put(0, 1);
    glyph.put(2, 5);
    glyph.put(1, 1);
    edge(glyph, 512, 0);
    edge(glyph, 0, 512);
    edge(glyph, -512, 0);
    edge(glyph, 0, -512);
    glyph.put(0, 6);
    Bytes record;
    u16(record, 2);
    record.push_back(4); /* Wide character codes. */
    record.push_back(0); /* Language code. */
    record.push_back(1);
    record.push_back('A');
    u16(record, 1);
    u16(record, 4);
    u16(record, static_cast<unsigned int>(glyph.b.size()) + 4);
    append(record, glyph.b);
    u16(record, 'A');
    return record;
}


/* EN: Export native artwork or a face from a provider with its own eager ABC.
 * RU: Экспортировать графику или шрифт из библиотеки с собственным немедленным ABC. */
Bytes linked_artwork(LinkedArt kind)
{
    Bytes tags, record, empty;
    as3_tags(tags, "provider must not run");
    tag(tags, FVM_SWF_TAG_DEFINE_SHAPE3, shape(1, FVM_SWF_TAG_DEFINE_SHAPE3));
    u16(record, 2);
    if (kind == FontArt)
    {
        tag(tags, FVM_SWF_TAG_DEFINE_FONT2, linked_font());
    }
    else if (kind == ButtonArt)
    {
        const unsigned char states[] = {
            0, 0, 0, /* Menu flags and empty action offset. */
            FVM_SWF_BUTTON_UP | FVM_SWF_BUTTON_OVER | FVM_SWF_BUTTON_DOWN | FVM_SWF_BUTTON_HIT,
            1, 0, 1, 0, 0, 0, /* Shape ID, depth, identity matrix and color transform. */
            0
        };
        for (size_t i = 0; i < sizeof(states); ++i)
        {
            record.push_back(states[i]);
        }
        tag(tags, FVM_SWF_DEFINE_BUTTON2, record);
    }
    else
    {
        Bytes child;
        u16(child, 5); /* The importer binds its own ID 5. */
        u16(child, 1);
        tag(child, FVM_SWF_TAG_PLACE_OBJECT2, place(6, 1, 1, 0, 0));
        tag(child, FVM_SWF_TAG_SHOW_FRAME, empty);
        tag(child, FVM_SWF_TAG_END, empty);
        tag(tags, FVM_SWF_TAG_DEFINE_SPRITE, child);
        u16(record, 2);
        tag(record, FVM_SWF_TAG_PLACE_OBJECT2, place(38, 1, 5, 0, 0, "nested"));
        tag(record, FVM_SWF_TAG_SHOW_FRAME, empty);
        tag(record, FVM_SWF_TAG_SHOW_FRAME, empty);
        tag(record, FVM_SWF_TAG_END, empty);
        tag(tags, FVM_SWF_TAG_DEFINE_SPRITE, record);
    }
    export_tag(tags, 2);
    tag(tags, FVM_SWF_TAG_SHOW_FRAME, empty);
    tag(tags, FVM_SWF_TAG_END, empty);
    Bytes result = movie(tags, 1);
    result[3] = FVM_SWF_VERSION_9;
    return result;
}


/* EN: Bind the re-exported local character and construct it through ABC and a timeline placement.
 * RU: Связать повторно экспортированный символ и создать его из ABC и размещением на шкале. */
Bytes linked_import(LinkedArt kind)
{
    Bytes tags, attrs(4), binding, empty;
    attrs[0] = FVM_SWF_FILE_ATTRIBUTES_AS3;
    tag(tags, FVM_SWF_TAG_FILE_ATTRIBUTES, attrs);
    import_tag(tags, "assets/middle.swf", 5, true);
    const bool button = kind == ButtonArt;
    const bool font = kind == FontArt;
    abc_tag(tags, swf_import_class::declare(font ? "flash.text" : "flash.display",
        font ? "Font" : button ? "SimpleButton" : "MovieClip",
        font ? "fontName" : button ? "upState" : "totalFrames", button), true);
    u16(binding, 1);
    u16(binding, 5);
    text(binding, "LinkedTile");
    tag(tags, FVM_SWF_TAG_SYMBOL_CLASS, binding);
    abc_tag(tags, swf_import_class::instantiate(), false);
    if (!font)
    {
        tag(tags, FVM_SWF_TAG_PLACE_OBJECT2, place(38, 1, 5, 0, 0, "linked"));
    }
    tag(tags, FVM_SWF_TAG_SHOW_FRAME, empty);
    tag(tags, FVM_SWF_TAG_END, empty);
    Bytes result = movie(tags, 1);
    result[3] = FVM_SWF_VERSION_9;
    return result;
}


/* EN: Check both construction paths, original artwork, and transactional kind rejection.
 * RU: Проверить оба пути создания, исходную графику и отклонение неверного типа до публикации. */
void verify_linked(FVM_Context *context, Reader &reader, LinkedArt kind)
{
    std::vector<std::string> lines;
    FVM_Object *root = 0;
    const Bytes input = linked_import(kind);
    reader.artwork = linked_artwork(kind);
    reader.middle = reexporting_movie(true);
    expect(fvm_avm1_set_trace_rooted(context, capture, &lines, 0) == FVM_OK, "install trace for imported constructors");
    expect(fvm_load_memory(context, input.begin(), input.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_OK && root, "link the imported character's class");
    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "construct the imported instances");
    const bool font = kind == FontArt;
    const char *expected = font ? "A" : kind == ButtonArt ? "true" : "2";
    expect(lines.size() == (font ? 1U : 2U) && lines.front() == expected && lines.back() == expected,
        "construct each alias with its original assets and leave provider scripts inactive");
    if (!font)
    {
        FVM_Value placed, source, hit;
        expect(fvm_object_get(context, root, "linked", &placed) == FVM_OK && placed.type == FVM_VALUE_OBJECT &&
            fvm_movieclip_get_source(context, placed.object, &source) == FVM_OK && source.type == FVM_VALUE_STRING &&
            !std::strcmp(source.string, "/project/assets/artwork.swf") &&
            fvm_exec_clip_hit_point(context, placed.object, 8, 8, 1, &hit) == FVM_OK && hit.boolean,
            "retain the placed alias's source and hit geometry");
    }
    reader.artwork = linked_artwork(kind == ButtonArt ? SpriteArt : ButtonArt);
    expect(fvm_load_memory(context, input.begin(), input.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_INVALID_ARGUMENT && !root && reader.opened == reader.released,
        "reject an imported class with the wrong artwork kind before publishing the root");
    expect(fvm_avm1_set_trace_rooted(context, 0, 0, 0) == FVM_OK, "remove imported constructors' trace");
}
}


/* EN: Cover both import versions, absent readers and cyclic dependencies.
 * RU: Проверить обе версии импорта, отсутствие источника и цикл зависимостей. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK, "initialize VM");
    Reader reader;
    reader.opened = reader.released = 0;
    reader.artwork = library_movie();
    reader.middle = reexporting_movie(false);

    const Bytes input = importing_movie("assets/middle.swf", true);
    FVM_Object *root = 0;
    expect(fvm_load_memory(context, input.begin(), input.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_UNSUPPORTED && !root, "require the host reader for actual imports");
    expect(fvm_swf_set_library_reader(context, "/project/main.swf", resolve, &reader) == FVM_OK, "install the reader");
    verify(context, reader, true);
    verify(context, reader, false);
    const Bytes recursive = importing_movie("./main.swf", true);
    expect(fvm_load_memory(context, recursive.begin(), recursive.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_INVALID_ARGUMENT && !root && reader.opened == reader.released,
        "reject a canonical cycle before publishing the movie");
    verify(context, reader, true);
    verify_avm2(context, reader, FVM_EXECUTION_INTERPRETER);
    verify_linked(context, reader, SpriteArt);
    verify_linked(context, reader, ButtonArt);
    verify_linked(context, reader, FontArt);
    verify_avm2(context, reader, FVM_EXECUTION_JIT);
    verify_linked(context, reader, SpriteArt);
    verify_linked(context, reader, ButtonArt);
    verify_linked(context, reader, FontArt);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
}

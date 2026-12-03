/* Copyright (c) 2026 bhgv
 * EN: Run shared SWF dictionaries through the stock importer and stage renderer.
 * RU: Проверка внешних словарей SWF через штатный импорт и отрисовку сцены.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "flashvm/swf.h"
#include "flashvm/execution.h"
#include "../src/swf/format_constants.h"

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


/* EN: Return a library exporting a one-frame sprite with visible vector artwork.
 * RU: Вернуть библиотеку с экспортом однокадрового спрайта и видимой векторной фигурой. */
Bytes library_movie()
{
    Bytes tags, sprite, empty;
    tag(tags, FVM_SWF_TAG_DEFINE_SHAPE3, shape(1, FVM_SWF_TAG_DEFINE_SHAPE3));
    u16(sprite, 2);
    u16(sprite, 1);
    tag(sprite, FVM_SWF_TAG_PLACE_OBJECT2, place(6, 1, 1, 0, 0));
    tag(sprite, FVM_SWF_TAG_SHOW_FRAME, empty);
    tag(sprite, FVM_SWF_TAG_END, empty);
    tag(tags, FVM_SWF_TAG_DEFINE_SPRITE, sprite);
    export_tag(tags, 2);
    tag(tags, FVM_SWF_TAG_SHOW_FRAME, empty);
    tag(tags, FVM_SWF_TAG_END, empty);
    return movie(tags, 1);
}


/* EN: Encode a root importing the same sprite twice with different local IDs.
 * RU: Закодировать корень с двумя импортами одного спрайта под разными ID. */
Bytes importing_movie(const char *reference, bool extended)
{
    Bytes tags, empty;
    import_tag(tags, reference, 5, extended);
    import_tag(tags, reference, 8, extended);
    tag(tags, FVM_SWF_TAG_PLACE_OBJECT2, place(38, 1, 5, 0, 0, "first"));
    tag(tags, FVM_SWF_TAG_PLACE_OBJECT2, place(38, 2, 8, 640, 0, "second"));
    tag(tags, FVM_SWF_TAG_SHOW_FRAME, empty);
    tag(tags, FVM_SWF_TAG_END, empty);
    Bytes result = movie(tags, 1);
    result[3] = extended ? 8 : 5;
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
void verify(FVM_Context *context, Reader &reader, bool extended)
{
    const Bytes input = importing_movie("assets/middle.swf", extended);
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
    Bytes tags, empty;
    import_tag(tags, "artwork.swf", 12, true);
    export_tag(tags, 12);
    tag(tags, FVM_SWF_TAG_SHOW_FRAME, empty);
    tag(tags, FVM_SWF_TAG_END, empty);
    reader.middle = movie(tags, 1);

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
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
}

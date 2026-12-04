/* Copyright (c) 2026 bhgv
 * EN: Drive original-style embedded fonts and authored glyph runs through SWF playback.
 * RU: Проверка встроенных шрифтов и размещения глифов через воспроизведение SWF.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "flashvm/swf.h"
#include "../src/render/movie_raster.h"


/* EN: Stop at the first incorrect SWF status or rendered sample.
 * RU: Остановить проверку при первом неверном статусе или пикселе. */
static void expect(bool ok, const char *description)
{
    if (!ok)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Encode one horizontal or vertical font edge with sufficient signed bits.
 * RU: Закодировать ребро глифа со знаковым смещением нужной ширины. */
static void glyph_edge(Bits &bits, long delta, bool vertical)
{
    bits.put(1, 1);
    bits.put(1, 1);
    bits.put(13, 4);
    bits.put(0, 1);
    bits.put(vertical ? 1 : 0, 1);
    bits.put((unsigned long)delta, 15);
}


/* EN: Supply a square glyph with identical proportions in all three font generations.
 * RU: Сформировать квадратный глиф с одинаковыми пропорциями для трёх форматов шрифта. */
static Bytes glyph(unsigned int font_tag)
{
    const long extent = font_tag == 75 ? 10240 : 512;
    Bits shape_bits;
    shape_bits.put(1, 4);
    shape_bits.put(0, 4);
    shape_bits.put(0, 1);
    shape_bits.put(2, 5);
    shape_bits.put(1, 1);
    glyph_edge(shape_bits, extent, false);
    glyph_edge(shape_bits, extent, true);
    glyph_edge(shape_bits, -extent, false);
    glyph_edge(shape_bits, -extent, true);
    shape_bits.put(0, 6);
    return shape_bits.b;
}


/* EN: Supply one font and its glyph. bad_offset makes the glyph overlap the offset table.
 * RU: Сформировать шрифт из одного глифа. bad_offset помещает глиф внутрь таблицы смещений. */
static Bytes font(unsigned int font_tag, bool bad_offset)
{
    Bytes result;
    u16(result, 9);
    Bytes outline = glyph(font_tag);
    if (font_tag == 10)
    {
        u16(result, bad_offset ? 3 : 2);
    }
    else
    {
        const unsigned int flags = font_tag == 75 ? 12 : 4;
        result.push_back((unsigned char)flags);
        result.push_back(0);
        result.push_back(1);
        result.push_back('A');
        u16(result, 1);
        if (font_tag == 75)
        {
            u32(result, bad_offset ? 7 : 8);
            u32(result, (unsigned int)outline.size() + 8);
        }
        else
        {
            u16(result, bad_offset ? 3 : 4);
            u16(result, (unsigned int)outline.size() + 4);
        }
    }
    append(result, outline);
    if (font_tag != 10)
    {
        u16(result, 'A');
    }
    return result;
}


/* EN: Position two glyphs using a nonzero matrix translation, pen offset and advance.
 * RU: Разместить два глифа с ненулевой матрицей, смещением пера и шагом. */
static Bytes text(unsigned int text_tag, bool bad_index, unsigned int font_id, bool mixed)
{
    Bytes result;
    u16(result, 22);
    Bits bounds;
    bounds.put(12, 5);
    bounds.put(0, 12);
    bounds.put(640, 12);
    bounds.put(0, 12);
    bounds.put(320, 12);
    append(result, bounds.b);
    Bits translation;
    translation.put(0, 1);
    translation.put(0, 1);
    translation.put(8, 5);
    translation.put(20, 8);
    translation.put(20, 8);
    append(result, translation.b);
    result.push_back(1);
    result.push_back(12);
    result.push_back(0x8f);
    u16(result, font_id);
    result.push_back(25);
    result.push_back(74);
    result.push_back(200);
    if (text_tag == 33)
    {
        result.push_back(255);
    }
    u16(result, 40);
    u16(result, 40);
    u16(result, 320);
    result.push_back(mixed ? 1 : 2);
    Bits entries;
    entries.put(bad_index ? 1 : 0, 1);
    entries.put(240, 12);
    if (mixed)
    {
        append(result, entries.b);
        result.push_back(0x88); /* Switch to the local font and retain the pen position and color. */
        u16(result, 9);
        u16(result, 320);
        result.push_back(1);
        entries = Bits();
    }
    entries.put(0, 1);
    entries.put(0, 12);
    append(result, entries.b);
    result.push_back(0);
    return result;
}


/* EN: Import a linked font under a new ID from the given library.
 * RU: Импортировать шрифт из указанной библиотеки под новым ID. */
static void import_font(Bytes &tags, const char *library, unsigned int id, unsigned int version)
{
    Bytes link;
    text(link, library);
    if (version == 8)
    {
        link.push_back(1);
        link.push_back(0);
    }
    u16(link, 1);
    u16(link, id);
    text(link, "SharedFont");
    tag(tags, version == 8 ? 71 : 57, link);
}


/* EN: Assemble the source movie with optional SWF 8 text metadata and a normal placement.
 * RU: Собрать фильм со служебными записями текста SWF 8 и обычным размещением. */
static Bytes text_movie(unsigned int font_tag, unsigned int version, bool bad_offset, bool bad_index,
    bool shared = false)
{
    Bytes tags, empty;
    if (version == 8)
    {
        Bytes attributes(4);
        attributes[0] = 1;
        tag(tags, 69, attributes);
        Bytes limits;
        u16(limits, 256);
        u16(limits, 15);
        tag(tags, 65, limits);
    }
    tag(tags, 24, empty);
    const bool mixed = shared && version == 8;
    if (shared)
    {
        if (!bad_offset)
        {
            import_font(tags, "font.swf", 17, version);
        }
    }
    if (!shared || mixed)
    {
        tag(tags, font_tag, font(font_tag, !shared && bad_offset));
    }
    if (font_tag == 10)
    {
        Bytes info;
        u16(info, 9);
        info.push_back(1);
        info.push_back('X');
        info.push_back(0);
        info.push_back('A');
        tag(tags, 13, info);
    }
    if (font_tag == 75 && !shared)
    {
        Bytes zones;
        u16(zones, 9);
        zones.push_back(0);
        zones.push_back(2);
        for (unsigned int index = 0; index < 8; ++index)
        {
            zones.push_back(0);
        }
        zones.push_back(3);
        tag(tags, 73, zones);
    }
    const unsigned int text_tag = font_tag == 10 || (shared && version == 7) ? 11 : 33;
    tag(tags, text_tag, text(text_tag, bad_index, shared ? 17 : 9, mixed));
    if (version == 8)
    {
        Bytes settings(12);
        settings[0] = 22;
        tag(tags, 74, settings);
    }
    if (version < 3)
    {
        Bytes place1;
        u16(place1, 22);
        u16(place1, 1);
        place1.push_back(0);
        tag(tags, 4, place1);
    }
    else
    {
        tag(tags, 26, place(6, 1, 22, 0, 0));
    }
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes result = movie(tags, 1);
    result[3] = (unsigned char)version;
    return result;
}


/* EN: Verify pixels from real timeline playback and recording. The same source
 * is exercised in portable builds through import and timing without a raster backend.
 * RU: Проверить пиксели при воспроизведении и записи кадра. Переносимый профиль
 * проверяет тот же файл через импорт и часы без растеризации. */
static void check_movie(FVM_Context *context, unsigned int font_tag, unsigned int version, bool shared = false)
{
    Bytes bytes = text_movie(font_tag, version, false, false, shared);
    expect(fvm_load_memory(context, bytes.begin(), bytes.size()) == FVM_OK, "load text movie");
    FVM_Object *root = 0;
    expect(fvm_swf_root(context, &root) == FVM_OK && root, "import embedded font and text symbol");
    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "place glyph runs");
    unsigned char pixels[32 * 16 * 4] = {0};
    FVM_RasterSurface surface = {pixels, 32, 16, 128};
    FVM_Result rendered = fvm_movieclip_render(context, root, &surface);
    if (rendered == FVM_OK)
    {
        const unsigned char color[] = {25, 74, 200, 255};
        expect(!std::memcmp(pixels + (4 * 32 + 4) * 4, color, 4), "first glyph color and position");
        expect(!std::memcmp(pixels + (4 * 32 + 16) * 4, color, 4), "second glyph honors advance");
        expect(pixels[(4 * 32 + 12) * 4 + 3] == 0, "transparent inter-glyph space");
        unsigned char copied[sizeof(pixels)] = {0};
        FVM_RasterSurface target = {copied, 32, 16, 128};
        FVM_Affine view = {1, 0, 0, 1, 0, 0};
        FVM_RasterColor clear = {0, 0, 0, 0};
        FVM_MovieRaster *recorded = 0;
        expect(fvm_movie_raster_capture(context, root, &view, 32, 16, clear, &recorded) == FVM_OK,
            "capture glyph contours");
        FVM_Result played = fvm_movie_raster_draw(recorded, &target);
        fvm_movie_raster_destroy(recorded);
        expect(played == FVM_OK && !std::memcmp(copied, pixels, sizeof(pixels)), "recording and live raster agree");
    }
    else
    {
        expect(rendered == FVM_UNSUPPORTED, "only portable raster unavailability may skip pixel comparison");
    }

    for (unsigned int fault = 0; fault < 2; ++fault)
    {
        Bytes invalid = text_movie(font_tag, version, fault == 0, fault == 1, shared);
        FVM_Object *out = root;
        expect(fvm_movieclip_load_swf(context, invalid.begin(), invalid.size(), "invalid", &out) ==
            FVM_INVALID_ARGUMENT && !out, "bad font references or glyph records must fail without a published clip");
    }
}


/* EN: Own the source and optional re-exporting library through the import.
 * RU: Удержать исходную библиотеку и библиотеку повторного экспорта до конца импорта. */
struct FontLibrary
{
    Bytes source; /* SWF containing the original font. */
    Bytes relay;  /* Optional SWF importing and re-exporting that font. */
};


/* EN: Serve the independent library that owns the indexed glyphs.
 * RU: Отдать отдельную библиотеку, которой принадлежат глифы. */
static FVM_Result read_font_library(const char *, const char *reference, FVM_SWFLibrarySource *out, void *data)
{
    const FontLibrary &library = *static_cast<const FontLibrary *>(data);
    const bool source = !std::strcmp(reference, "source.swf");
    if (!source && std::strcmp(reference, "font.swf"))
    {
        return FVM_NOT_FOUND;
    }
    const Bytes &film = source || library.relay.empty() ? library.source : library.relay;
    out->bytes = film.begin();
    out->size = film.size();
    out->location = source ? "source.swf" : "font.swf";
    return FVM_OK;
}


/* EN: Export the selected ID, finish the timeline and return a versioned SWF.
 * RU: Экспортировать выбранный ID, завершить шкалу и вернуть SWF нужной версии. */
static Bytes exported_font(Bytes tags, unsigned int id, unsigned int version)
{
    Bytes exports, empty;
    u16(exports, 1);
    u16(exports, id);
    text(exports, "SharedFont");
    tag(tags, 56, exports);
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes library = movie(tags, 1);
    library[3] = (unsigned char)version;
    return library;
}


/* EN: Test an independent font dictionary and, for SWF 8, a re-exporting relay.
 * RU: Проверить отдельный словарь шрифтов и, для SWF 8, повторный экспорт. */
static void check_shared(FVM_Context *context, unsigned int font_tag, unsigned int version)
{
    Bytes tags;
    tag(tags, font_tag, font(font_tag, false));
    FontLibrary library;
    library.source = exported_font(tags, 9, version);
    if (version == 8)
    {
        tags.clear();
        import_font(tags, "source.swf", 31, version);
        library.relay = exported_font(tags, 31, version);
    }
    expect(fvm_swf_set_library_reader(context, "main.swf", read_font_library, &library) == FVM_OK,
        "provide the exported embedded font");
    check_movie(context, font_tag, version, true);
    expect(fvm_swf_set_library_reader(context, 0, 0, 0) == FVM_OK, "release the borrowed reader data");
}


/* EN: Exercise SWF 2, 3 and 8 through one runtime and release the owned context.
 * RU: Проверить SWF 2, 3 и 8 в одном рантайме и освободить контекст. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK, "config");
    expect(fvm_runtime_create(&config, &runtime) == FVM_OK, "runtime");
    expect(fvm_context_create(runtime, &context) == FVM_OK, "context");
    expect(fvm_standard_install(context) == FVM_OK, "standard objects");
    check_movie(context, 10, 2);
    check_movie(context, 48, 3);
    check_movie(context, 75, 8);
    check_shared(context, 48, 7);
    check_shared(context, 75, 8);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

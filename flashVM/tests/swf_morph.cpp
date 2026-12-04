/* Copyright (c) 2026 bhgv
 * EN: Verify morph geometry and color through authored timelines and graph transfer.
 * RU: Проверка геометрии и цвета морфинга через шкалы и перенос графа.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "../src/swf/morph.hpp"
#include "../src/swf/reader.hpp"

namespace
{


/* EN: Stop at the violated morph contract. / RU: Указать нарушенный контракт морфинга. */
void expect(bool condition, const char *description)
{
    if (!condition)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Write bounds for the rectangle and its optional curved upper edge.
 * RU: Записать границы прямоугольника с возможной кривой сверху. */
void bounds(Bytes &out, long left, long right)
{
    Bits bits;
    bits.put(16, 5);
    bits.put((unsigned long)left, 16);
    bits.put((unsigned long)right, 16);
    bits.put(0, 16);
    bits.put(320, 16);
    append(out, bits.b);
}


/* EN: Write the endpoint SHAPE, substituting a quadratic for the end's first straight edge.
 * RU: Записать SHAPE, заменив первое прямое ребро конечной фигуры квадратичной кривой. */
Bytes edges(bool end)
{
    Bits bits;
    bits.put(end ? 0 : 1, 4);
    bits.put(0, 4);
    bits.put(0, 1);
    bits.put(end ? 1 : 5, 5);
    bits.put(16, 5);
    bits.put(end ? 320 : 0, 16);
    bits.put(0, 16);
    if (!end)
    {
        bits.put(1, 1);
        edge(bits, 240, 0);
    }
    else
    {
        bits.put(1, 1);
        bits.put(0, 1);
        bits.put(9, 4);
        bits.put(240, 11);
        bits.put(80, 11);
        bits.put(240, 11);
        bits.put((unsigned long)-80, 11);
    }
    edge(bits, 0, 320);
    edge(bits, end ? -480 : -240, 0);
    edge(bits, 0, -320);
    bits.put(0, 6);
    return bits.b;
}


/* EN: Encode a strong red-to-blue change. Two equal-color stops exercise gradient interpolation too.
 * RU: Задать переход красного в синий. Две одноцветные точки проверяют интерполяцию градиента. */
void fills(Bytes &out, bool gradient)
{
    const unsigned char red[] = {240, 24, 8, 255};
    const unsigned char blue[] = {8, 24, 240, 255};
    out.push_back(1);
    out.push_back(gradient ? 0x10 : 0);
    if (gradient)
    {
        append(out, matrix(0, 0));
        append(out, matrix(320, 0));
        out.push_back(2);
    }
    for (unsigned index = 0; index < (gradient ? 2U : 1U); ++index)
    {
        if (gradient)
        {
            out.push_back((unsigned char)(index * 255));
        }
        for (size_t byte = 0; byte < sizeof(red); ++byte)
        {
            out.push_back(red[byte]);
        }
        if (gradient)
        {
            out.push_back((unsigned char)(index * 255));
        }
        for (size_t byte = 0; byte < sizeof(blue); ++byte)
        {
            out.push_back(blue[byte]);
        }
    }
    out.push_back(0); /* Empty line style bank. */
}


/* EN: Make both tag formats and advance normalized Ratio from zero to one.
 * RU: Собрать оба варианта тега и провести Ratio от нуля до единицы. */
Bytes build(bool extended, bool gradient, bool bad_offset)
{
    Bytes tags, record, start, empty;
    u16(record, 9);
    bounds(record, 0, 240);
    bounds(record, 320, 800);
    if (extended)
    {
        bounds(record, 0, 240);
        bounds(record, 320, 800);
        record.push_back(1);
    }
    fills(start, gradient);
    append(start, edges(false));
    u32(record, (unsigned long)start.size() - (bad_offset ? 1 : 0));
    append(record, start);
    append(record, edges(true));
    tag(tags, extended ? FVM_SWF_TAG_DEFINE_MORPH2 : FVM_SWF_TAG_DEFINE_MORPH, record);
    tag(tags, 26, place(6, 1, 9, 0, 0));
    tag(tags, 1, empty);
    for (unsigned frame = 0; frame < 2; ++frame)
    {
        Bytes selection = place(1, 1, 0, 0, 0);
        selection[0] |= 16;
        u16(selection, frame ? 65535 : 32768);
        tag(tags, 26, selection);
        tag(tags, 1, empty);
    }
    tag(tags, 0, empty);
    Bytes bytes = movie(tags, 3);
    bytes[3] = extended ? 8 : 3;
    return bytes;
}


/* EN: Check both placement and RGBA at a sample shared by each valid interior.
 * RU: Проверить размещение и RGBA в точке соответствующей фигуры. */
void verify(FVM_Context *context, FVM_Object *root, unsigned frame)
{
    const unsigned width = 42, height = 16;
    unsigned char rgba[width * height * 4] = {0};
    FVM_RasterSurface surface = {rgba, width, height, width * 4};
    const FVM_Result rendered = fvm_movieclip_render(context, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (rendered == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    expect(rendered == FVM_OK, "render interpolated shape");
    const unsigned sample[] = {5, 18, 30};
    const unsigned char colors[3][4] = {{240, 24, 8, 255}, {124, 24, 124, 255}, {8, 24, 240, 255}};
    expect(!std::memcmp(rgba + (8 * width + sample[frame]) * 4, colors[frame], 4), "interpolate color and geometry");
    expect(!rgba[(8 * width + (frame ? 2 : 31)) * 4 + 3], "retain the moved outer bounds");
}


/* EN: Transfer a midpoint and ensure its end shape remains usable in the destination.
 * RU: Перенести промежуточную фигуру и проверить достижимость конечной в получателе. */
void transfer(FVM_Context *context, FVM_Context *other, FVM_Object *root)
{
    FVM_Value value, copy;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = root;
    unsigned char *bytes = 0;
    size_t size = 0;
    expect(fvm_value_serialize(context, &value, &bytes, &size) == FVM_OK, "store both morph endpoints");
    expect(fvm_value_deserialize(other, bytes, size, &copy) == FVM_OK, "restore a morph");
    fvm_serialized_free(bytes);
    expect(fvm_gc_pin(other, copy.object) == FVM_OK, "retain the restored scene");
    verify(other, copy.object, 1);
    expect(fvm_movieclip_advance(other, copy.object, 1) == FVM_OK, "advance restored morph");
    verify(other, copy.object, 2);
    verify(context, root, 1);
}


/* EN: Verify the shared unsigned FIXED8 limit precedes paired RGBA values.
 * RU: Проверить общий беззнаковый предел FIXED8 перед парой значений RGBA. */
void miter_styles()
{
    const unsigned char styles[] = {
        0, 1,                          /* No fills and one stroke. */
        160, 0, 240, 0,                /* Start and end widths in twips. */
        0x67, 2, 0x80, 1,             /* Butt start, square end, miter 1.5, no scale, hinted. */
        255, 0, 0, 255, 0, 0, 255, 255 /* Opaque red to opaque blue. */
    };
    FVM_SWFReader reader(styles, sizeof(styles));
    FVM_SWFMorphPaints fills, lines;
    expect(fvm_swf_read_morph_styles(reader, true, fills, lines) == FVM_OK && lines.size() == 1,
        "read both ends of a miter style");
    const FVM_SWFMorphPaint &paint = lines[0];
    expect(paint.start.stroke_join == 2 && paint.end.stroke_join == 2 &&
        paint.start.stroke_cap == 1 && paint.end.stroke_cap == 1 &&
        paint.start.stroke_end_cap == 2 && paint.end.stroke_end_cap == 2 &&
        paint.start.stroke_scale == 3 && paint.end.stroke_scale == 3 &&
        paint.start.stroke_hint && paint.end.stroke_hint &&
        paint.start.stroke_miter_limit == 1.5 && paint.end.stroke_miter_limit == 1.5 &&
        paint.start.rgb == 0xff0000 && paint.end.rgb == 0x0000ff, "preserve miter limit and paired colors");
    FVM_SWFReader short_reader(styles, 9);
    lines.clear();
    expect(fvm_swf_read_morph_styles(short_reader, true, fills, lines) == FVM_INVALID_ARGUMENT && lines.empty(),
        "reject a truncated miter limit");
}
}


int main()
{
    miter_styles();
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *other = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "create runtime");
    expect(fvm_context_create(runtime, &context) == FVM_OK && fvm_context_create(runtime, &other) == FVM_OK,
        "create independent contexts");
    expect(fvm_standard_install(context) == FVM_OK, "install the display runtime");
    for (unsigned variant = 0; variant < 2; ++variant)
    {
        const bool extended = variant != 0;
        Bytes bytes = build(extended, extended, false);
        FVM_Object *root = 0;
        expect(fvm_movieclip_load_swf(context, bytes.begin(), bytes.size(), "morph", &root) == FVM_OK && root,
            "import paired shapes");
        expect(fvm_gc_pin(context, root) == FVM_OK, "retain morph movie");
        for (unsigned frame = 0; frame < 4; ++frame)
        {
            expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "advance Ratio");
            verify(context, root, frame % 3);
            if (frame == 1)
            {
                transfer(context, other, root);
            }
        }
        bytes = build(extended, extended, true);
        expect(fvm_movieclip_load_swf(context, bytes.begin(), bytes.size(), "bad", &root) == FVM_INVALID_ARGUMENT && !root,
            "reject an incorrect end-edge offset");
    }
    fvm_context_destroy(other);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

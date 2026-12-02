/* Copyright (c) 2026 bhgv
 * EN: Check actual SWF mask pixels during placement, movement, seek and removal.
 * RU: Проверка пикселей маски SWF при размещении, движении, переходе и снятии.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "flashvm/swf.h"
#include "../src/render/movie_raster.h"


/* EN: Stop at the violated mask contract. / RU: Сообщить о нарушенном контракте маски. */
static void expect(bool ok, const char *description)
{
    if (!ok)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Supply a PlaceObject2/3 mask payload with its inclusive end depth.
 * RU: Сформировать PlaceObject2/3 с последней глубиной маскирования включительно. */
static Bytes mask(bool modern, unsigned int flags, unsigned int depth, unsigned int character,
    long x, unsigned int end)
{
    Bytes result = place(flags, depth, character, x, 0);
    result[0] |= 0x40;
    u16(result, end);
    if (modern)
    {
        Bytes extended;
        extended.push_back(result[0]);
        extended.push_back(0);
        for (size_t index = 1; index < result.size(); ++index)
        {
            extended.push_back(result[index]);
        }
        result.swap(extended);
    }
    return result;
}


/* EN: Author crossing mask spans and an unmasked item above them. Timelines
 * move and remove the first mask before looping to the same initial result.
 * RU: Создать пересекающиеся диапазоны масок и объект над ними. Шкала
 * перемещает и снимает первую маску, затем возвращается к началу. */
static Bytes masked_movie(bool modern, bool invalid)
{
    Bytes tags, empty;
    tag(tags, 32, shape(9, 32));
    const unsigned int place_tag = modern ? 70 : 26;
    tag(tags, place_tag, mask(modern, 6, 1, 9, 0, invalid ? 1 : 3));
    tag(tags, place_tag, mask(modern, 6, 2, 9, 80, 4));
    tag(tags, 26, place(6, 3, 9, 0, 0));
    tag(tags, 26, place(6, 4, 9, 0, 160));
    tag(tags, 26, place(6, 5, 9, 480, 0));
    tag(tags, 1, empty);
    tag(tags, 26, place(5, 1, 0, 260, 0));
    tag(tags, 1, empty);
    Bytes removal;
    u16(removal, 1);
    tag(tags, 28, removal);
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes result = movie(tags, 3);
    result[3] = modern ? 8 : 5;
    return result;
}


/* EN: Compare each known transparent gap and visible fill to captured replay.
 * RU: Сверить известные прозрачные места и заливки с записью кадра. */
static void check_pixels(FVM_Context *context, FVM_Object *root, bool moved)
{
    const unsigned int width = 48;
    const unsigned int height = 16;
    unsigned char live[width * height * 4] = {0};
    FVM_RasterSurface surface = {live, width, height, width * 4};
    FVM_Result drawn = fvm_movieclip_render(context, root, &surface);
    if (drawn == FVM_UNSUPPORTED)
    {
        return; /* No raster backend in the portable profile. */
    }
    expect(drawn == FVM_OK, "render masked root");
    expect(live[(6 * width + 2) * 4 + 3] == 0, "mask geometry is invisible outside clip intersection");
    expect(live[(6 * width + 8) * 4] == (moved ? 0 : 255), "covered fill follows the moving mask");
    expect(live[(6 * width + 14) * 4] == 255, "covered fill survives both mask spans");
    expect(live[(12 * width + 8) * 4] == 255, "second mask still applies after the first one's depth");
    expect(live[(6 * width + 19) * 4 + 3] == 0, "outside fill and above mask edge stays empty");
    expect(live[(6 * width + 28) * 4] == 255, "higher sibling is outside both ranges");

    unsigned char copied[sizeof(live)] = {0};
    FVM_RasterSurface target = {copied, width, height, width * 4};
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor zero = {0, 0, 0, 0};
    FVM_MovieRaster *recording = 0;
    expect(fvm_movie_raster_capture(context, root, &view, width, height, zero, &recording) == FVM_OK,
        "capture masked root");
    FVM_Result replayed = fvm_movie_raster_draw(recording, &target);
    fvm_movie_raster_destroy(recording);
    expect(replayed == FVM_OK && !std::memcmp(live, copied, sizeof(live)), "mask replay matches direct raster");
}


/* EN: Import both tag generations and validate playback, malformed depth and seeks.
 * RU: Импортировать оба поколения тега и проверить воспроизведение, глубины и переходы. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK, "config");
    expect(fvm_runtime_create(&config, &runtime) == FVM_OK, "runtime");
    expect(fvm_context_create(runtime, &context) == FVM_OK, "context");
    expect(fvm_standard_install(context) == FVM_OK, "standard objects");
    for (unsigned int generation = 0; generation < 2; ++generation)
    {
        Bytes bytes = masked_movie(generation != 0, false);
        expect(fvm_load_memory(context, bytes.begin(), bytes.size()) == FVM_OK, "load mask movie");
        FVM_Object *root = 0;
        expect(fvm_swf_root(context, &root) == FVM_OK && root, "import masks by depth interval");
        for (unsigned int tick = 0; tick < 4; ++tick)
        {
            expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "advance masked timeline");
            check_pixels(context, root, tick == 1);
        }
        bytes = masked_movie(generation != 0, true);
        FVM_Object *invalid = root;
        expect(fvm_movieclip_load_swf(context, bytes.begin(), bytes.size(), "invalid", &invalid) ==
            FVM_INVALID_ARGUMENT && !invalid, "reject a mask ending at its own depth");
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

/* Copyright (c) 2026 bhgv
 * EN: Pixel-level composition, affine clipping and invalid-input atomicity
 * from deterministic native snapshots, separate from the decoder regression.
 * RU: Пиксельная композиция, отсечение и атомарность ошибок по нативным
 * тестовым снимкам, отдельно от проверки декодера.
 */
#define FVM_SCENE_FIXTURE_ONLY
#include "swf_scene.cpp"
#include "../src/standard/connection/net_stream.hpp"
#include "flashvm/stage_video.h"
#include "flashvm/stage.h"
#include "flashvm/swf.h"
#include <cfloat>
#include <limits>

namespace
{
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "stage video composite line %d: %s\n", __LINE__, #condition); \
    std::exit(EXIT_FAILURE); } } while (0) /* Report failed test and stop / Ошибка теста. */

enum { Width = 8, Height = 6, Stride = Width * 4 + 8 }; /* Deliberately padded RGBA rows. */


/* EN: Fill the raster with opaque black, preserve marked padding.
 * RU: Заполнить растр непрозрачным чёрным, отметить padding. */
void prepare(unsigned char *pixels)
{
    std::memset(pixels, 19, Stride * Height);
    for (unsigned int y = 0; y < Height; ++y)
    {
        for (unsigned int x = 0; x < Width; ++x)
        {
            unsigned char *p = pixels + y * Stride + x * 4;
            p[0] = p[1] = p[2] = 0;
            p[3] = 255;
        }
    }
}


/* EN: Compare one pixel to expected straight RGBA with a useful diagnostic.
 * RU: Сверить пиксель с ожидаемым RGBA и указать координаты при ошибке. */
void pixel(const unsigned char *pixels, unsigned int x, unsigned int y,
           unsigned int r, unsigned int g, unsigned int b, unsigned int a = 255)
{
    const unsigned char *p = pixels + y * Stride + x * 4;
    if (p[0] != r || p[1] != g || p[2] != b || p[3] != a)
    {
        std::fprintf(stderr, "pixel (%u,%u): %u,%u,%u,%u != %u,%u,%u,%u\n",
            x, y, unsigned(p[0]), unsigned(p[1]), unsigned(p[2]), unsigned(p[3]), r,g,b,a);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Make a real native stream and bind its plane before copying test pixels.
 * No transport/codec claims here: the decoded-FLV test is stage_video_planes.
 * RU: Создать нативный поток и привязать плоскость до копирования пикселей.
 * Проверка транспорта/кодека находится в stage_video_planes. */
FVM_Object *source(FVM_Context *context, FVM_Object *connection, unsigned int plane,
                   unsigned int width, const unsigned char *rgba)
{
    FVM_Value argument;
    fvm_value_undefined(&argument);
    argument.type = FVM_VALUE_OBJECT;
    argument.object = connection;
    FVM_Object *stream = 0;
    CHECK(fvm_construct(context, "NetStream", 1, &argument, &stream) == FVM_OK);
    CHECK(fvm_stage_video_attach(context, plane, stream) == FVM_OK);
    FVM_NetStreamState *native = fvm_net::state(context, stream);
    CHECK(native);
    native->media.width = width;
    native->media.height = 1;
    native->media.pixels.resize(width * 4U);
    std::memcpy(native->media.pixels.begin(), rgba, width * 4U);
    fvm_stage_video_present(context, *native);
    return stream;
}


/* EN: Ensure the same owner-local frame is sampled at a new host transform.
 * RU: Проверить выборку одного снимка при новом преобразовании хоста. */
void verify_layers(FVM_Context *context)
{
    unsigned char pixels[Stride * Height];
    unsigned char before[sizeof(pixels)];
    FVM_RasterSurface target = {pixels, Width, Height, Stride};
    const FVM_Affine view = {2, 0, 0, 2, 0, 0};
    FVM_StageVideoPlacement a = {-1, 1, 3, 2, 0};
    FVM_StageVideoPlacement b = {1, 1, 3, 1, 0};
    CHECK(fvm_stage_video_place(context, 0, &a) == FVM_OK);
    CHECK(fvm_stage_video_place(context, 1, &b) == FVM_OK);
    FVM_StageVideoInfo revision;
    revision.struct_size = sizeof(revision);
    CHECK(fvm_stage_video_info(context, 1, &revision) == FVM_OK);
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_OK);
    pixel(pixels, 0, 0, 0, 0, 0);
    pixel(pixels, 0, 2, 0, 0, 255);
    pixel(pixels, 2, 2, 128, 0, 127); /* Red half-alpha in front of blue. */
    pixel(pixels, 4, 2, 128, 0, 0);   /* Same half-alpha over black. */
    pixel(pixels, 5, 2, 0, 255, 0);   /* Second source pixel. */
    pixel(pixels, 7, 3, 0, 255, 0);
    pixel(pixels, 3, 4, 0, 0, 255);
    pixel(pixels, 4, 4, 0, 0, 0);
    for (unsigned int y = 0; y < Height; ++y)
    {
        for (unsigned int offset = Width * 4; offset < Stride; ++offset)
        {
            CHECK(pixels[y * Stride + offset] == 19);
        }
    }
    FVM_StageVideoInfo after;
    after.struct_size = sizeof(after);
    CHECK(fvm_stage_video_info(context, 1, &after) == FVM_OK && after.revision == revision.revision);
    a.depth = 1;
    CHECK(fvm_stage_video_place(context, 0, &a) == FVM_OK);
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_OK);
    pixel(pixels, 2, 2, 0, 0, 255); /* Reversed depth puts blue on top. */
    pixel(pixels, 5, 2, 0, 255, 0);

    /* EN: Hide the first plane; rotate the second 90 degrees into the raster.
     * RU: Скрыть первую плоскость, повернуть вторую на 90 градусов. */
    a.width = 0;
    CHECK(fvm_stage_video_place(context, 0, &a) == FVM_OK);
    const FVM_Affine rotated = {0, 1, -1, 0, 4, 0};
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &rotated) == FVM_OK);
    pixel(pixels, 2, 1, 128, 0, 0);
    pixel(pixels, 2, 3, 0, 255, 0);
    pixel(pixels, 1, 1, 0, 0, 0);
    pixel(pixels, 2, 4, 0, 0, 0);

    /* EN: A sheared rectangle must not paint its empty bounding-box corners.
     * RU: Скошенный прямоугольник не красит пустые углы bounding box. */
    b.x = 0;
    b.y = 0;
    b.width = 2;
    b.height = 2;
    CHECK(fvm_stage_video_place(context, 1, &b) == FVM_OK);
    const FVM_Affine shear = {1, 0, 1, 1, 0, 0};
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &shear) == FVM_OK);
    pixel(pixels, 0, 1, 0, 0, 0);
    pixel(pixels, 1, 1, 128, 0, 0);
    pixel(pixels, 2, 1, 0, 255, 0);

    /* EN: Later invalid plane or invalid view/stride leaves the entire target.
     * RU: Ошибка поздней плоскости либо матрицы/stride сохраняет растр. */
    a.width = 3;
    CHECK(fvm_stage_video_place(context, 0, &a) == FVM_OK);
    b.x = DBL_MAX;
    b.width = DBL_MAX;
    CHECK(fvm_stage_video_place(context, 1, &b) == FVM_OK);
    prepare(pixels);
    std::memcpy(before, pixels, sizeof(pixels));
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_INVALID_ARGUMENT);
    CHECK(!std::memcmp(before, pixels, sizeof(pixels)));
    FVM_Affine invalid = view;
    invalid.xx = 0;
    CHECK(fvm_stage_video_composite(context, &target, &invalid) == FVM_INVALID_ARGUMENT);
    invalid = view;
    invalid.x0 = std::numeric_limits<double>::quiet_NaN();
    CHECK(fvm_stage_video_composite(context, &target, &invalid) == FVM_INVALID_ARGUMENT);
    target.stride = 1;
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_INVALID_ARGUMENT);
    target.stride = Stride;
    CHECK(!std::memcmp(before, pixels, sizeof(pixels)));

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    /* EN: Prove the same front-to-back host order with live display-list paint.
     * RU: Проверить тот же порядок хоста с живым display list. */
    b.width = 0;
    CHECK(fvm_stage_video_place(context, 1, &b) == FVM_OK);
    FVM_Object *root = 0;
    CHECK(fvm_swf_root(context, &root) == FVM_OK && root);
    rectangle(context, root); /* Original red square drawn by native MovieClip. */
    a.x = 0;
    a.y = 0;
    a.width = 8;
    a.height = 6;
    CHECK(fvm_stage_video_place(context, 0, &a) == FVM_OK);
    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &identity) == FVM_OK);
    pixel(pixels, 3, 3, 0, 0, 255);
    CHECK(fvm_movieclip_render_view(context, root, &target, &identity) == FVM_OK);
    pixel(pixels, 3, 3, 255, 0, 0);
#endif
}

/* EN: Paint a known 4x4 source with independent axes, pan edges, zoom limits
 * and rotation. Verify failed and unchanged writes are atomic.
 * RU: Рисовать известный источник 4x4 с независимыми осями, краями pan,
 * границами zoom и поворотом. Проверить атомарность ошибочных записей. */
void verify_sampling(FVM_Context *context, FVM_Object *stream)
{
    FVM_NetStreamState *native = fvm_net::state(context, stream);
    CHECK(native);
    native->media.width = 4;
    native->media.height = 4;
    native->media.pixels.resize(4U * 4U * 4U);
    for (unsigned int y = 0; y < 4U; ++y)
    {
        for (unsigned int x = 0; x < 4U; ++x)
        {
            unsigned char *p = native->media.pixels.begin() + (y * 4U + x) * 4U;
            p[0] = static_cast<unsigned char>(x * 50U);
            p[1] = static_cast<unsigned char>(y * 50U);
            p[2] = 17;
            p[3] = 255;
        }
    }
    fvm_stage_video_present(context, *native);
    const FVM_StageVideoPlacement hidden = {0, 0, 0, 0, 0};
    const FVM_StageVideoPlacement visible = {0, 0, 4, 4, 0};
    CHECK(fvm_stage_video_place(context, 0, &hidden) == FVM_OK);
    CHECK(fvm_stage_video_place(context, 1, &visible) == FVM_OK);
    FVM_StageVideoSampling sampling;
    CHECK(fvm_stage_video_get_sampling(context, 1, &sampling) == FVM_OK);
    CHECK(sampling.pan_x == 0 && sampling.pan_y == 0 && sampling.zoom_x == 1 && sampling.zoom_y == 1);
    FVM_StageVideoInfo before, after;
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    CHECK(fvm_stage_video_info(context, 1, &before) == FVM_OK);
    int redraw = -1;
    CHECK(fvm_stage_take_update(context, &redraw) == FVM_OK && redraw);
    CHECK(fvm_stage_video_set_sampling(context, 1, &sampling) == FVM_OK);
    CHECK(fvm_stage_get_update(context, &redraw) == FVM_OK && !redraw);
    CHECK(fvm_stage_video_info(context, 1, &after) == FVM_OK && before.revision == after.revision);

    unsigned char pixels[Stride * Height];
    FVM_RasterSurface target = {pixels, Width, Height, Stride};
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_OK);
    pixel(pixels, 0, 0, 0, 0, 17);
    pixel(pixels, 3, 3, 150, 150, 17);
    pixel(pixels, 4, 3, 0, 0, 0);
    sampling.zoom_x = 2;
    sampling.zoom_y = 2;
    sampling.pan_x = -1;
    sampling.pan_y = -1;
    CHECK(fvm_stage_video_set_sampling(context, 1, &sampling) == FVM_OK);
    CHECK(fvm_stage_get_update(context, &redraw) == FVM_OK && redraw);
    CHECK(fvm_stage_video_info(context, 1, &after) == FVM_OK && before.revision != after.revision);
    unsigned char raw[64];
    CHECK(fvm_stage_video_copy(context, 1, before.revision, raw, sizeof(raw)) == FVM_NOT_FOUND);
    CHECK(fvm_stage_video_copy(context, 1, after.revision, raw, sizeof(raw)) == FVM_OK &&
          raw[0] == 0 && raw[60] == 150 && raw[61] == 150);
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_OK);
    pixel(pixels, 0, 0, 0, 0, 17);
    pixel(pixels, 3, 3, 50, 50, 17);
    sampling.pan_x = 1;
    sampling.pan_y = 1;
    CHECK(fvm_stage_video_set_sampling(context, 1, &sampling) == FVM_OK);
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_OK);
    pixel(pixels, 0, 0, 100, 100, 17);
    pixel(pixels, 3, 3, 150, 150, 17);
    sampling.pan_x = 0;
    sampling.pan_y = 0;
    CHECK(fvm_stage_video_set_sampling(context, 1, &sampling) == FVM_OK);
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_OK);
    pixel(pixels, 0, 0, 50, 50, 17);
    pixel(pixels, 3, 3, 100, 100, 17);
    sampling.pan_x = 1;
    sampling.pan_y = -1;
    sampling.zoom_x = 4;
    sampling.zoom_y = 1;
    CHECK(fvm_stage_video_set_sampling(context, 1, &sampling) == FVM_OK);
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_OK);
    pixel(pixels, 0, 0, 150, 0, 17);
    pixel(pixels, 3, 3, 150, 150, 17);
    const FVM_Affine rotated = {0, 1, -1, 0, 4, 0};
    prepare(pixels);
    CHECK(fvm_stage_video_composite(context, &target, &rotated) == FVM_OK);
    pixel(pixels, 3, 0, 150, 0, 17);
    pixel(pixels, 0, 3, 150, 150, 17);
    pixel(pixels, 4, 0, 0, 0, 0);

    CHECK(fvm_stage_video_info(context, 1, &before) == FVM_OK);
    const FVM_StageVideoSampling invalids[] = {
        {1.01, 0, 1, 1}, {0, -1.01, 1, 1}, {0, 0, 0.99, 1}, {0, 0, 1, 8.01},
        {0, std::numeric_limits<double>::quiet_NaN(), 1, 1},
        {0, 0, std::numeric_limits<double>::infinity(), 1}
    };
    CHECK(fvm_stage_take_update(context, &redraw) == FVM_OK && redraw);
    for (size_t i = 0; i < sizeof(invalids) / sizeof(*invalids); ++i)
    {
        CHECK(fvm_stage_video_set_sampling(context, 1, &invalids[i]) == FVM_INVALID_ARGUMENT);
    }
    CHECK(fvm_stage_get_update(context, &redraw) == FVM_OK && !redraw);
    CHECK(fvm_stage_video_info(context, 1, &after) == FVM_OK && before.revision == after.revision);
    FVM_StageVideoSampling check;
    CHECK(fvm_stage_video_get_sampling(context, 1, &check) == FVM_OK);
    CHECK(check.pan_x == 1 && check.pan_y == -1 && check.zoom_x == 4 && check.zoom_y == 1);
    CHECK(fvm_stage_video_get_sampling(context, 2, &check) == FVM_INVALID_ARGUMENT && check.zoom_x == 4);
    CHECK(fvm_stage_video_configure(context, 1) == FVM_OK);
    CHECK(fvm_stage_video_configure(context, 2) == FVM_OK);
    CHECK(fvm_stage_video_get_sampling(context, 1, &check) == FVM_OK);
    CHECK(check.pan_x == 0 && check.pan_y == 0 && check.zoom_x == 1 && check.zoom_y == 1);
}

}


/* [GC:] EN: Exercise two distinct rooted streams, collect, composite and retire.
 * RU: Проверить два отдельных потока с корнями, GC, композицию и удаление. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    Bytes tags, empty;
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    const Bytes swf = movie(tags, 1);
    CHECK(fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK);
    CHECK(fvm_stage_video_configure(context, 2) == FVM_OK);
    FVM_Object *connection = 0;
    CHECK(fvm_construct(context, "NetConnection", 0, 0, &connection) == FVM_OK);
    FVM_Value null_value, result;
    fvm_value_undefined(&null_value);
    null_value.type = FVM_VALUE_NULL;
    CHECK(fvm_object_call(context, connection, "connect", 1, &null_value, &result) == FVM_OK);
    const unsigned char blue[] = {0, 0, 255, 255};
    const unsigned char front[] = {255, 0, 0, 128, 0, 255, 0, 255};
    source(context, connection, 0, 1, blue);
    FVM_Object *front_stream = source(context, connection, 1, 2, front);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    verify_layers(context);
    verify_sampling(context, front_stream);
    CHECK(fvm_stage_video_configure(context, 0) == FVM_OK);
    unsigned char pixels[Stride * Height], before[sizeof(pixels)];
    prepare(pixels);
    std::memcpy(before, pixels, sizeof(pixels));
    FVM_RasterSurface target = {pixels, Width, Height, Stride};
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_OK);
    CHECK(!std::memcmp(pixels, before, sizeof(pixels)));
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    std::puts("PASS StageVideo affine composition, alpha, depth, clipping, display order, pan/zoom and atomic rejection");
    return EXIT_SUCCESS;
}

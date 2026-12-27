/* Copyright (c) 2026 bhgv
 * EN: Extended detached-raster polling, later-layer refusal and cache evidence.
 * RU: Расширенный опрос независимого растра, отказ позднего слоя и кэш.
 */
#include "../src/render/movie_raster.hpp"
#include "../src/render/movie_raster_cache.hpp"
#include "flashvm/movie_raster.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if !defined(NO_GRAPHICS)
namespace
{
/* EN: Report a failed native invariant. / RU: Сообщить о нарушении условия. */
void expect(bool success, const char *description)
{
    if (!success)
    {
        std::fprintf(stderr, "shader work poll: %s\n", description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Record a one-pixel path at column x. Caller owns the path.
 * RU: Записать однопиксельный путь в столбце x. Владение у вызывающего. */
FVM_Path *pixel(double x)
{
    FVM_Path *path = 0;
    expect(fvm_path_create(&path) == FVM_OK && path, "allocate path");
    FVM_PathCommand vertex;
    std::memset(&vertex, 0, sizeof(vertex));
    const double points[4][2] = {{x, 1}, {x + 1, 1}, {x + 1, 2}, {x, 2}};
    for (size_t i = 0; i < 4; ++i)
    {
        vertex.verb = i ? FVM_PATH_LINE : FVM_PATH_MOVE;
        vertex.x[0] = points[i][0];
        vertex.y[0] = points[i][1];
        expect(fvm_path_add(path, &vertex) == FVM_OK, "add vertex");
    }
    vertex.verb = FVM_PATH_CLOSE;
    expect(fvm_path_add(path, &vertex) == FVM_OK, "close path");
    return path;
}


/* EN: Add a copied original shader with a single nearest sample, optional
 * alpha write and one positive extension. group and path are independent.
 * RU: Добавить скопированный шейдер с ближайшей выборкой, необязательной
 * записью альфы и одним расширением. group и path независимы. */
void add_layer(FVM_MovieRaster *job, FVM_RasterCache *cache, double x, FVM_RasterColor color, bool opaque)
{
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 12, '_', 'O', 'u', 't', 'C', 'o', 'o', 'r', 'd', 0,
        FVM_PBJ_OP_PARAMETER, 2, 4, 1, 0, 15, 'o', 'u', 't', 0,
        FVM_PBJ_OP_TEXTURE, 7, 4, 's', 'r', 'c', 0,
        FVM_PBJ_OP_SAMPLE_NEAREST, 1, 0, 0xf0, 0, 0, 0x10, 7
    };
    const unsigned char alpha[] = {FVM_PBJ_OP_LOAD, 1, 0, 0x10, 0x3f, 0x80, 0, 0};
    FVM_DisplayFilter filter;
    filter.kind = FVM_FILTER_SHADER;
    filter.shader_code.assign(code, code + sizeof(code));
    if (opaque)
    {
        for (size_t i = 0; i < sizeof(alpha); ++i)
        {
            filter.shader_code.push_back(alpha[i]);
        }
    }
    filter.shader_input.resize(2);
    filter.shader_coordinate = 0;
    filter.shader_source = 7;
    filter.shader_extensions.right = 1;
    fvm_detail::vector<FVM_DisplayFilter> filters;
    filters.push_back(filter);
    FVM_MovieRaster *group = 0;
    FVM_Path *path = pixel(x);
    expect(fvm_movie_raster_effect(job, FVM_BLEND_NORMAL, filters, &group, cache, false) == FVM_OK &&
        fvm_movie_raster_path(group, path, color, 0, 0, false) == FVM_OK, "record shader layer");
    fvm_path_destroy(path);
}


/* EN: Record per-attempt progress; fail selected stage or sample in one layer.
 * RU: Записать прогресс попытки; отказать на выбранном проходе или отсчёте слоя. */
struct Probe
{
    size_t layers;        /* EN: Started preparations. / RU: Начатые подготовки. */
    size_t samples;       /* EN: Visited samples. / RU: Посещённые отсчёты. */
    size_t operations;    /* EN: Sum of reported ops. / RU: Сумма числа команд. */
    size_t refuse_layer;  /* EN: Preparation layer to refuse. / RU: Слой для отказа подготовки. */
    bool refuse_sample;   /* EN: Refuse last sample. / RU: Отклонить последний отсчёт. */
};


/* EN: Refuse the selected shader during compile, preserving exact OOM code.
 * RU: Отказать при компиляции выбранного шейдера с точным кодом OOM. */
FVM_Result preparation(void *opaque, FVM_PbjPrepareStage stage, size_t completed, size_t total)
{
    Probe &probe = *static_cast<Probe *>(opaque);
    if (completed >= total)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (stage == FVM_PBJ_PREPARE_COUNT && !completed)
    {
        ++probe.layers;
    }
    return probe.layers == probe.refuse_layer && stage == FVM_PBJ_PREPARE_COMPILE && completed == 1 ?
        FVM_OUT_OF_MEMORY : FVM_OK;
}


/* EN: Record actual work boundary, refusing only the final sample if armed.
 * RU: Учитывать действительную границу работы; при установке отказать на последнем отсчёте. */
FVM_Result sample(void *opaque, size_t completed, size_t total, size_t operations)
{
    Probe &probe = *static_cast<Probe *>(opaque);
    if (total != 2 || completed >= total || operations < 1 || operations > 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    ++probe.samples;
    probe.operations += operations;
    return probe.refuse_sample && completed == 1 ? FVM_ERROR : FVM_OK;
}


/* EN: Test early failure, later-layer rollback, cache reuse, exact work,
 * optional callbacks and row padding of one independent scene.
 * RU: Проверить ранний отказ, откат позднего слоя, кэш, точный бюджет,
 * необязательные callbacks и заполнение строк независимой сцены. */
void exercise()
{
    const FVM_RasterColor clear = {0, 0, 0, 0};
    const FVM_RasterColor red = {255, 0, 0, 255};
    const FVM_RasterColor blue = {0, 0, 255, 255};
    FVM_MovieRaster *job = fvm_movie_raster_create(6, 3, clear);
    FVM_RasterCache *first = fvm_raster_cache_create(0);
    FVM_RasterCache *second = fvm_raster_cache_create(0);
    expect(job && first && second, "create independent scene and caches");
    add_layer(job, first, 1, red, false);
    add_layer(job, second, 3, blue, true);
    unsigned char pixels[84], before[84], rendered[84];
    std::memset(pixels, 77, sizeof(pixels));
    std::memcpy(before, pixels, sizeof(pixels));
    FVM_RasterSurface target = {pixels, 6, 3, 28};
    Probe state = {0, 0, 0, 2, false};
    expect(fvm_movie_raster_draw_shader_work_poll(job, &target, 1, preparation, sample, &state) == FVM_OUT_OF_MEMORY &&
        !state.layers && !state.samples && !std::memcmp(pixels, before, sizeof(pixels)), "frame budget before callbacks");
    expect(fvm_movie_raster_draw_shader_work_poll(job, &target, 4096, preparation, sample, &state) == FVM_OUT_OF_MEMORY &&
        state.layers == 2 && state.samples == 2 && state.operations == 2 &&
        !std::memcmp(pixels, before, sizeof(pixels)), "late compile refusal and earlier completed cache");
    std::memset(&state, 0, sizeof(state));
    state.refuse_sample = true;
    expect(fvm_movie_raster_draw_shader_work_poll(job, &target, 4096, preparation, sample, &state) == FVM_ERROR &&
        state.layers == 1 && state.samples == 2 && state.operations == 4 &&
        !std::memcmp(pixels, before, sizeof(pixels)), "retry only uncached layer and reject last sample");
    std::memset(&state, 0, sizeof(state));
    expect(fvm_movie_raster_draw_shader_work_poll(job, &target, 4096, preparation, sample, &state) == FVM_OK &&
        state.layers == 1 && state.samples == 2 && state.operations == 4 &&
        pixels[32] == 255 && pixels[35] == 255 && pixels[42] == 255 && pixels[43] == 255 &&
        pixels[47] == 255 && pixels[24] == 77 && pixels[52] == 77 && pixels[80] == 77,
        "success with exact op counts and padding");
    std::memcpy(rendered, pixels, sizeof(pixels));
    std::memcpy(pixels, before, sizeof(pixels));
    std::memset(&state, 0, sizeof(state));
    state.refuse_layer = 1;
    state.refuse_sample = true;
    expect(fvm_movie_raster_draw_shader_work_poll(job, &target, 4096, preparation, sample, &state) == FVM_OK &&
        !state.layers && !state.samples && !std::memcmp(pixels, rendered, sizeof(pixels)), "cache hits have no preparation or samples");
    std::memcpy(pixels, before, sizeof(pixels));
    expect(fvm_movie_raster_draw_shader_work_poll(job, &target, 4096, 0, 0, 0) == FVM_OK &&
        !std::memcmp(pixels, rendered, sizeof(pixels)), "null callbacks still atomic");
    fvm_movie_raster_destroy(job);
    fvm_raster_cache_release(second);
    fvm_raster_cache_release(first);
    job = fvm_movie_raster_create(6, 3, clear);
    expect(job != 0, "create uncached job");
    add_layer(job, 0, 1, red, false);
    std::memcpy(pixels, before, sizeof(pixels));
    std::memset(&state, 0, sizeof(state));
    state.refuse_layer = 1;
    expect(fvm_movie_raster_draw_shader_work_poll(job, &target, 4096, preparation, 0, &state) == FVM_OUT_OF_MEMORY &&
        state.layers == 1 && !state.samples && !std::memcmp(pixels, before, sizeof(pixels)), "prepare-only refusal");
    std::memset(&state, 0, sizeof(state));
    state.refuse_sample = true;
    expect(fvm_movie_raster_draw_shader_work_poll(job, &target, 4096, 0, sample, &state) == FVM_ERROR &&
        !state.layers && state.samples == 2 && state.operations == 2 &&
        !std::memcmp(pixels, before, sizeof(pixels)), "sample-only refusal without preparation callback");
    fvm_movie_raster_destroy(job);
}
}
#endif


/* EN: Run with a raster backend; report explicit skip otherwise.
 * RU: Запустить при наличии растеризации, иначе явно пропустить. */
int main()
{
#if defined(NO_GRAPHICS)
    std::puts("Requires an AGG or Cairo raster backend");
    return 77;
#else
    exercise();
    std::puts("Shader work poll: late refusal, retry, work and cache passed");
    return 0;
#endif
}

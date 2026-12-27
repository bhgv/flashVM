/* Copyright (c) 2026 bhgv
 * EN: Compose independent PBJ plan, texture snapshot and atomic raster output.
 * RU: Объединить независимый план PBJ, снимок текстуры и атомарный вывод растра.
 */
#include "flashvm/pbj_filter_render.h"
#include "pbj_float_private.h"
#include "pbj_rgba_private.h"


/* EN: Borrow the primary native source and forward other texture requests.
 * RU: Заимствовать основной нативный источник и передать прочую выборку.
 */
typedef struct FilterSamples {
    FVM_PbjTextureView source;          /* EN: Packed snapshot. / RU: Упакованный снимок. */
    const FVM_PbjFilterRender *request; /* EN: Immutable binding request. / RU: Запрос. */
} FilterSamples;


/* EN: Verify a pitched surface's accessible span before executing callbacks.
 * RU: Проверить доступность растра со строковым шагом до вызовов.
 */
static int surface_valid(const FVM_RasterSurface *surface, size_t bytes)
{
    return surface && surface->pixels &&
        pbj_rgba_span(surface->width, surface->height, surface->stride, bytes);
}


/* EN: Sample the overridden source with the whole-source zero-border policy.
 * Other texture bindings retain the caller's explicit sampling policy.
 * RU: Выбирать подставленный источник по нулевой границе целого растра.
 * Остальные текстуры используют политику выборки вызывающего.
 */
static FVM_Result sample_filter(void *opaque, unsigned int index, FVM_PbjTextureFilter filter,
    float x, float y, float *result, size_t count)
{
    FilterSamples *samples;

    samples = (FilterSamples *)opaque;
    if (index == samples->request->source_index) {
        return fvm_pbj_texture_sample(&samples->source, x, y, filter,
            FVM_PBJ_TEXTURE_ZERO, result, count);
    }
    if (!samples->request->extra) {
        return FVM_NOT_FOUND;
    }
    return samples->request->extra(samples->request->extra_opaque, index,
        filter, x, y, result, count);
}


/* EN: Obtain an exact representable float array count or zero on overflow.
 * RU: Получить точное представимое число float-ячеек либо ноль при переполнении.
 */
static size_t cell_count(size_t width, size_t height, size_t channels)
{
    if (!width || !height || !channels || height > (size_t)-1 / width ||
        width * height > (size_t)-1 / sizeof(float) / channels) {
        return 0;
    }
    return width * height * channels;
}


/* EN/RU: See pbj_filter_render.h. / См. pbj_filter_render.h. */
FVM_Result fvm_pbj_filter_render_rgba8(const FVM_PbjFilterRender *request,
    const FVM_RasterSurface *source, size_t source_bytes,
    FVM_RasterSurface *destination, size_t destination_bytes,
    float *source_cells, size_t source_count, float *output_cells, size_t output_count)
{
    FVM_PbjFilterGrid geometry;
    FVM_PbjFloatGrid grid;
    FilterSamples samples;
    FVM_Result status;
    const FVM_PbjFloatPlan *plan;
    size_t needed_source;
    size_t needed_output;

    if (!request || !request->plan || !surface_valid(source, source_bytes) ||
        !surface_valid(destination, destination_bytes)) {
        return FVM_INVALID_ARGUMENT;
    }
    plan = request->plan;
    if (plan->info.input_count != request->input_count ||
        (request->input_count && !request->input) ||
        (request->coordinate != FVM_PBJ_GRID_NO_COORDINATE &&
            (request->input_count < 2 || request->coordinate > request->input_count - 2 ||
                plan->input_bank[request->coordinate] || plan->input_bank[request->coordinate + 1]))) {
        return FVM_INVALID_ARGUMENT;
    }
    if (plan->info.output_count < 3 || plan->info.output_count > 4 ||
        fvm_pbj_float_texture_channels(plan, request->source_index) != 4 ||
        source->width > FVM_PBJ_TEXTURE_MAX_EXTENT || source->height > FVM_PBJ_TEXTURE_MAX_EXTENT) {
        return FVM_UNSUPPORTED;
    }
    status = fvm_pbj_filter_extended_grid(source->width, source->height,
        &request->extensions, destination->width, destination->height,
        request->x, request->y, &geometry);
    if (status != FVM_OK || !geometry.width || !geometry.height) {
        return status;
    }
    if (plan->texture_count > 1 && !request->extra) {
        return FVM_INVALID_ARGUMENT;
    }
    needed_source = cell_count(source->width, source->height, 4);
    needed_output = cell_count(geometry.width, geometry.height, plan->info.output_count);
    if (!needed_source || !needed_output) {
        return FVM_OUT_OF_MEMORY;
    }
    if (!source_cells || !output_cells || source_count != needed_source || output_count != needed_output) {
        return FVM_INVALID_ARGUMENT;
    }

    /* EN: Source/destination aliasing is safe because sampling reads only
     * the private normalized snapshot until the final visible publication.
     * RU: Пересечение растров допустимо: выборка читает только частный
     * нормированный снимок вплоть до финальной видимой публикации.
     */
    status = fvm_pbj_rgba8_texture(source->pixels, source_bytes, source->width,
        source->height, source->stride, 4, source_cells, source_count);
    if (status != FVM_OK) {
        return status;
    }
    samples.source.cells = source_cells;
    samples.source.cell_count = source_count;
    samples.source.width = source->width;
    samples.source.height = source->height;
    samples.source.channels = 4;
    samples.request = request;
    grid.width = geometry.width;
    grid.height = geometry.height;
    grid.coordinate = request->coordinate;
    grid.origin_x = geometry.origin_x;
    grid.origin_y = geometry.origin_y;
    grid.step_x = grid.step_y = 1.0;
    status = fvm_pbj_number_grid_run(plan, &grid, request->input, request->input_count,
        sample_filter, &samples, output_cells, output_count, request->poll, request->poll_opaque, NULL);
    if (status != FVM_OK) {
        return status;
    }
    return fvm_pbj_float_rgba8_region(output_cells, output_count, geometry.width, geometry.height,
        (unsigned int)plan->info.output_count, request->transparent, &geometry.clip,
        destination, destination_bytes);
}

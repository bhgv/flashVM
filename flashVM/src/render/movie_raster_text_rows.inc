/* Copyright (c) 2026 bhgv
 * EN: Retain native scanline coverage for independent visible rows.
 * RU: Сохранять нативное покрытие пикселей независимых видимых строк.
 */
#include "movie_raster_cache.hpp"
#include "movie_raster_plane.hpp"
#include "../capi/path_internal.hpp"
#include "agg_pixfmt_rgba.h"
#ifdef RENDER_JOBS
#include "flashvm/render_jobs.h"
#endif
#include <algorithm>
#include <cstring>

#define FVM_TEXT_RASTER_ROW_LIMIT 256U /* Maximum row planes per detached paint. */
#define FVM_TEXT_RASTER_PRECISION_MARGIN 1 /* Include pixels at the finite-precision ink edge. */
#define FVM_TEXT_ROW_BATCH_BYTES (4U * 1024U * 1024U) /* Total pixels for one prepared coverage batch. */
#define FVM_TEXT_ROW_RASTER_WORKERS 2U /* Workers allowed for an uncached row batch. */
#define FVM_TEXT_ROW_PARALLEL_MINIMUM 6U /* Minimum misses to justify starting a batch. */

namespace
{
/* EN: One native row coverage plane and its integer destination.
 * RU: Растр покрытия одной строки и его целочисленная позиция. */
struct TextRasterRow
{
    RasterPlane coverage;                /* Frozen alpha, independent of the text color. */
    fvm_detail::vector<unsigned char> key; /* Exact cache key, adopted on admission. */
    FVM_Path *path;                       /* Owned normalized geometry on a miss. */
    unsigned width, height;              /* Clipped coverage dimensions. */
    int x, y;                            /* Origin after the recording offset. */
    bool complete;                       /* Set only after a worker writes its tile. */

    /* EN: Prepare an empty row. / RU: Подготовить пустую строку. */
    TextRasterRow() : path(0), width(0), height(0), x(0), y(0), complete(false) {}

    /* EN: Release remaining vector geometry. / RU: Освободить оставшуюся геометрию. */
    ~TextRasterRow() { fvm_path_destroy(path); }
};


/* EN: Own a fixed array of disjoint rows until all coverage is ready to blend.
 * RU: Владеть набором непересекающихся строк до готовности к композиции. */
struct TextRasterRows
{
    TextRasterRow *rows; /* Owned temporary views of native cache entries. */

    /* EN: Prepare count empty views. / RU: Подготовить count пустых видов. */
    explicit TextRasterRows(size_t count) : rows(new TextRasterRow[count]) {}

    /* EN: Drop references on exit. / RU: Освободить ссылки при выходе. */
    ~TextRasterRows() { delete[] rows; }

  private:
    TextRasterRows(const TextRasterRows &);
    TextRasterRows &operator=(const TextRasterRows &);
};


/* EN: Transform one glyph contour command into the clipped raster's coordinates.
 * RU: Преобразовать команду контура глифа в координаты отсечённого растера. */
bool row_command(const FVM_Path *glyphs, size_t index, const FVM_Affine &transform, FVM_PathCommand &command)
{
    if (fvm_path_get(glyphs, index, &command) != FVM_OK)
    {
        return false;
    }
    const unsigned points = command.verb == FVM_PATH_CLOSE ? 0 : command.verb == FVM_PATH_CUBIC ? 3 :
        command.verb == FVM_PATH_QUADRATIC ? 2 : 1;
    for (unsigned i = 0; i < points; ++i)
    {
        command.x[i] = transform.xx * command.x[i] + transform.x0;
        command.y[i] = transform.yy * command.y[i] + transform.y0;
    }
    return true;
}


/* EN: Build an exact key without allocating or copying contour objects on a hit.
 * RU: Собрать точный ключ без выделения и копирования контуров при попадании в кэш. */
bool text_row_key(const FVM_Path *glyphs, size_t first, size_t end, const FVM_Affine &transform,
    unsigned width, unsigned height, bool antialias, fvm_detail::vector<unsigned char> &key)
{
    const size_t count = end - first;
    const size_t command_bytes = sizeof(FVM_PathVerb) + sizeof(double) * 6;
    const unsigned header[] = {width, height, antialias ? 1U : 0U};
    if (count > (FVM_BITMAP_CACHE_KEY_BYTES - sizeof(header)) / command_bytes)
    {
        return false;
    }
    key.resize(sizeof(header) + count * command_bytes);
    std::memcpy(key.begin(), header, sizeof(header));
    unsigned char *cursor = key.begin() + sizeof(header);
    for (size_t i = first; i < end; ++i, cursor += command_bytes)
    {
        FVM_PathCommand command;
        if (!row_command(glyphs, i, transform, command))
        {
            return false;
        }
        std::memcpy(cursor, &command.verb, sizeof(command.verb));
        std::memcpy(cursor + sizeof(command.verb), command.x, sizeof(command.x));
        std::memcpy(cursor + sizeof(command.verb) + sizeof(command.x), command.y, sizeof(command.y));
    }
    return true;
}


/* EN: Prepare one clipped row and resolve its existing coverage, if available.
 * RU: Подготовить отсечённую строку и найти её готовое покрытие, если оно имеется. */
bool prepare_text_row(FVM_RasterCache *cache, FVM_RasterCache *halo, const FVM_Path *glyphs, size_t first, size_t end,
    bool antialias, const FVM_Affine &world, const FVM_PathBounds &clip,
    int &last_bottom, size_t &available, TextRasterRow &row)
{
    FVM_PathBounds bounds;
    if (fvm_path_bounds_range(*glyphs, first, end, bounds) != FVM_OK)
    {
        return false;
    }
    const double ink_left = world.xx * bounds.x_min + world.x0;
    const double ink_right = world.xx * bounds.x_max + world.x0;
    const double ink_top = world.yy * bounds.y_min + world.y0;
    const double ink_bottom = world.yy * bounds.y_max + world.y0;
    const double left = std::max<double>(clip.x_min, std::floor(ink_left - FVM_TEXT_RASTER_PRECISION_MARGIN));
    const double right = std::min<double>(clip.x_max, std::ceil(ink_right + FVM_TEXT_RASTER_PRECISION_MARGIN));
    const double top = std::max<double>(clip.y_min, std::floor(ink_top - FVM_TEXT_RASTER_PRECISION_MARGIN));
    const double bottom = std::min<double>(clip.y_max, std::ceil(ink_bottom + FVM_TEXT_RASTER_PRECISION_MARGIN));
    if (right <= left || bottom <= top)
    {
        return true;
    }
    if (top < last_bottom)
    {
        /* EN: One vector fill must resolve winding across intersecting rows.
         * RU: Общий векторный контур должен учитывать пересечение строк. */
        return false;
    }
    row.width = (unsigned)(right - left);
    row.height = (unsigned)(bottom - top);
    const size_t bytes = (size_t)row.width * row.height * 4U;
    if (bytes > FVM_BITMAP_CACHE_PIXEL_BYTES || bytes > available)
    {
        return false;
    }
    available -= bytes;
    last_bottom = (int)bottom;
    row.x = (int)left;
    row.y = (int)top;
    FVM_Affine transform = world;
    transform.x0 -= left;
    transform.y0 -= top;
    if (!text_row_key(glyphs, first, end, transform, row.width, row.height, antialias, row.key))
    {
        return false;
    }
    if (fvm_raster_cache_find(cache, row.key, row.coverage))
    {
        return true;
    }
    if (halo && fvm_raster_cache_find(halo, row.key, row.coverage))
    {
        fvm_raster_cache_store(cache, row.key, row.coverage);
        return true;
    }
    if (fvm_path_create(&row.path) != FVM_OK)
    {
        return false;
    }
    for (size_t i = first; i < end; ++i)
    {
        FVM_PathCommand command;
        if (!row_command(glyphs, i, transform, command) || fvm_path_add(row.path, &command) != FVM_OK)
        {
            return false;
        }
    }
    return true;
}


/* EN: Share only detached rows with the workers. Each miss has one writable slot.
 * RU: Передать рабочим потокам только независимые строки, по одному слоту на промах. */
struct TextCoverageBatch
{
    FVM_RasterCache *cache;                           /* Retained by the recording. */
    bool antialias;                                   /* Coverage mode for all rows. */
    TextRasterRow *misses[FVM_TEXT_RASTER_ROW_LIMIT]; /* Rows with exclusive writers. */
};


/* EN: Rasterize an independent row, publishing only a completely built plane.
 * RU: Растеризовать независимую строку и опубликовать только готовый растр. */
void raster_text_row(void *userdata, unsigned index)
{
    TextCoverageBatch &batch = *static_cast<TextCoverageBatch *>(userdata);
    TextRasterRow &row = *batch.misses[index];
    try
    {
        row.coverage.allocate(row.width, row.height);
        const FVM_RasterColor white = {255, 255, 255, 255};
        if (fvm_path_draw_quality(row.path, &row.coverage.surface, white, 0, 0, batch.antialias) == FVM_OK)
        {
            fvm_raster_cache_store(batch.cache, row.key, row.coverage);
            row.complete = true;
        }
    }
    catch (const std::bad_alloc &)
    {
        /* EN: Leave an incomplete row for vector fallback.
         * RU: Оставить незавершённую строку для вывода контура. */
    }
}


/* EN: Apply the same coverage blender as the AGG vector path.
 * RU: Применить тот же способ наложения покрытия, что и при выводе векторного контура AGG. */
void blend_text_rows(const TextRasterRows &rows, size_t count, FVM_RasterColor ink, FVM_RasterSurface &target)
{
    agg::rendering_buffer buffer(target.pixels, target.width, target.height, (int)target.stride);
    agg::pixfmt_rgba32_plain pixels(buffer);
    const agg::rgba8 color(ink.r, ink.g, ink.b, ink.a);
    for (size_t i = 0; i < count; ++i)
    {
        const TextRasterRow &row = rows.rows[i];
        const FVM_RasterSurface &source = row.coverage.surface;
        for (unsigned y = 0; y < source.height; ++y)
        {
            const unsigned char *p = source.pixels + y * source.stride + 3;
            for (unsigned x = 0; x < source.width; ++x, p += 4)
            {
                if (*p)
                {
                    pixels.blend_pixel(row.x + (int)x, row.y + (int)y, color, *p);
                }
            }
        }
    }
}
}


/* EN: Try the row cache before falling back to the exact aggregate vector draw.
 * RU: Использовать кэш строк, а при отказе отрисовать общий векторный контур. */
FVM_Result fvm_paint_text_rows(FVM_RasterCache *cache, const fvm_detail::vector<size_t> &ends,
    const FVM_Path *glyphs, const FVM_Affine &world, const FVM_TextFieldScrollInfo &viewport,
    FVM_RasterColor ink, bool antialias, unsigned long memory_limit, FVM_RasterSurface *target, bool parallel, FVM_RasterCache *halo)
{
    if (!cache || ends.empty() || ends.size() > FVM_TEXT_RASTER_ROW_LIMIT ||
        ends.back() != fvm_path_count(glyphs) || world.xy || world.yx || !(world.xx > 0) || !(world.yy > 0) ||
        !target->height || !target->width ||
        target->stride < (size_t)target->width * 4U || target->stride > (size_t)INT_MAX / target->height)
    {
        return FVM_NOT_FOUND;
    }
    FVM_PathBounds clip = {viewport.clip_x * world.xx + world.x0, viewport.clip_y * world.yy + world.y0,
        (viewport.clip_x + viewport.clip_width) * world.xx + world.x0,
        (viewport.clip_y + viewport.clip_height) * world.yy + world.y0};
    if (clip.x_min != std::floor(clip.x_min) || clip.y_min != std::floor(clip.y_min) ||
        clip.x_max != std::floor(clip.x_max) || clip.y_max != std::floor(clip.y_max))
    {
        return FVM_NOT_FOUND;
    }
    clip.x_min = std::max<double>(0, clip.x_min);
    clip.y_min = std::max<double>(0, clip.y_min);
    clip.x_max = std::min<double>(target->width, clip.x_max);
    clip.y_max = std::min<double>(target->height, clip.y_max);
    if (clip.x_min >= clip.x_max || clip.y_min >= clip.y_max)
    {
        return FVM_OK;
    }
    try
    {
        TextRasterRows rows(ends.size());
        TextCoverageBatch batch;
        batch.cache = cache;
        batch.antialias = antialias;
        unsigned misses = 0;
        size_t first = 0, available = FVM_TEXT_ROW_BATCH_BYTES;
        if (memory_limit && available > memory_limit / 2)
        {
            available = memory_limit / 2;
        }
        int last_bottom = 0;
        for (size_t i = 0; i < ends.size(); ++i)
        {
            if (ends[i] <= first || ends[i] > ends.back() ||
                !prepare_text_row(cache, halo, glyphs, first, ends[i], antialias, world, clip, last_bottom, available,
                    rows.rows[i]))
            {
                return FVM_NOT_FOUND;
            }
            first = ends[i];
            if (rows.rows[i].path)
            {
                batch.misses[misses++] = &rows.rows[i];
            }
        }
#ifdef RENDER_JOBS
        if (parallel && misses >= FVM_TEXT_ROW_PARALLEL_MINIMUM)
        {
            fvm_render_jobs_run(misses, FVM_TEXT_ROW_RASTER_WORKERS, raster_text_row, &batch);
        }
#else
        (void)parallel;
#endif
        for (unsigned i = 0; i < misses; ++i)
        {
            if (!batch.misses[i]->complete)
            {
                raster_text_row(&batch, i);
                if (!batch.misses[i]->complete)
                {
                    return FVM_NOT_FOUND;
                }
            }
        }
        if (target->pixels)
        {
            blend_text_rows(rows, ends.size(), ink, *target);
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_NOT_FOUND;
    }
}

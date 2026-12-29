/* Copyright (c) 2026 bhgv
 * EN: Check pixel parity and invalidation when a clipped widget skips capture.
 * RU: Сверка пикселей и инвалидирования, когда виджет пропускает запись.
 */
#include "../src/render/movie_raster.hpp"
#include "../src/render/movie_raster_cache.hpp"
#include <cstdio>
#include <cstring>

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
namespace
{
const unsigned Extent = 32; /* Square output for the detached recordings. */
const FVM_RasterColor Background = {23, 57, 91, 255}; /* Backdrop outside the clipped widget. */
const FVM_RasterColor Paper = {255, 243, 207, 255};   /* Opaque gutter background. */
const FVM_RasterColor Ink = {84, 71, 37, 196};        /* Antialiased drawing over the backing. */


/* EN: Own one fixture recording. / RU: Владеть одной записью проверки. */
struct Recording
{
    FVM_MovieRaster *job; /* Owned until the fixture ends. */

    /* EN: Prepare the small test surface. / RU: Подготовить тестовую поверхность. */
    Recording() : job(fvm_movie_raster_create(Extent, Extent, Background)) {}

    /* EN: Retire remaining paints. / RU: Освободить оставшиеся команды. */
    ~Recording() { fvm_movie_raster_destroy(job); }
};


/* EN: Record a rectangle in the supplied device-space bounds.
 * RU: Записать прямоугольник в заданных экранных границах. */
bool rectangle(FVM_MovieRaster *job, const FVM_PathBounds &box, FVM_RasterColor color)
{
    FVM_Path *path = 0;
    FVM_Result result = fvm_path_create(&path);
    const double x[] = {box.x_min, box.x_max, box.x_max, box.x_min};
    const double y[] = {box.y_min, box.y_min, box.y_max, box.y_max};
    for (unsigned i = 0; result == FVM_OK && i <= 4; ++i)
    {
        FVM_PathCommand command = {FVM_PATH_CLOSE, {0, 0, 0}, {0, 0, 0}};
        if (i < 4)
        {
            command.verb = i ? FVM_PATH_LINE : FVM_PATH_MOVE;
            command.x[0] = x[i];
            command.y[0] = y[i];
        }
        result = fvm_path_add(path, &command);
    }
    if (result == FVM_OK)
    {
        result = fvm_movie_raster_path(job, path, color, 0, 0, true);
    }
    fvm_path_destroy(path);
    return result == FVM_OK;
}


/* EN: Record the original clipped widget and optionally register it for retention.
 * RU: Записать исходный виджет с отсечением и при необходимости разрешить удержание. */
bool widget(Recording &record, FVM_RasterCache *cache, const FVM_OpaqueCropStamp &stamp, FVM_RasterColor backing)
{
    FVM_MovieRaster *mask = 0, *content = 0;
    const FVM_PathBounds mark = {11.25, 4.5, 14.5, 23.75};
    if (!record.job || fvm_movie_raster_mask(record.job, &mask) != FVM_OK ||
        !rectangle(mask, stamp.box, Paper) ||
        fvm_movie_raster_masked_region(record.job, mask, stamp.box, &content) != FVM_OK ||
        !rectangle(content, stamp.box, backing) || !rectangle(content, mark, Ink))
    {
        return false;
    }
    if (cache)
    {
        fvm_movie_raster_cache_crop(record.job, 0, cache, stamp);
    }
    return true;
}


/* EN: Compare independent renderings under the same opaque backdrop.
 * RU: Сравнить независимые отрисовки над одинаковой непрозрачной подложкой. */
bool same_pixels(Recording &reference, Recording &candidate)
{
    unsigned char first[Extent * Extent * 4], second[Extent * Extent * 4];
    FVM_RasterSurface a = {first, Extent, Extent, Extent * 4};
    FVM_RasterSurface b = {second, Extent, Extent, Extent * 4};
    return fvm_movie_raster_draw(reference.job, &a) == FVM_OK &&
        fvm_movie_raster_draw(candidate.job, &b) == FVM_OK && !std::memcmp(first, second, sizeof(first));
}


/* EN: A frozen hit matches the vector output, and a revision or partial opacity requires recapture.
 * RU: Готовый растр совпадает с контурным выводом. Ревизия или прозрачность требуют записи. */
bool verify(FVM_RasterCache *cache)
{
    FVM_OpaqueCropStamp stamp = {1, 1, 1, 1, 1, {10, 3, 21, 28}};
    Recording plain, cold, warm;
    if (!cold.job || !warm.job || fvm_movie_raster_retain_crop(cold.job, cache, stamp) ||
        !widget(plain, 0, stamp, Paper) || !widget(cold, cache, stamp, Paper) || !same_pixels(plain, cold) ||
        !fvm_movie_raster_retain_crop(warm.job, cache, stamp) || fvm_movie_raster_reused_crops(warm.job) != 1 ||
        fvm_movie_raster_count(warm.job) != 1 || !same_pixels(plain, warm))
    {
        return false;
    }

    ++stamp.revision;
    Recording changed_plain, changed, changed_warm;
    const FVM_RasterColor new_paper = {226, 231, 245, 255};
    if (!changed.job || !changed_warm.job || fvm_movie_raster_retain_crop(changed.job, cache, stamp) ||
        !widget(changed_plain, 0, stamp, new_paper) || !widget(changed, cache, stamp, new_paper) ||
        !same_pixels(changed_plain, changed) || !fvm_movie_raster_retain_crop(changed_warm.job, cache, stamp) ||
        !same_pixels(changed_plain, changed_warm) || !same_pixels(plain, warm))
    {
        return false;
    }

    ++stamp.revision;
    const FVM_RasterColor translucent = {255, 243, 207, 150};
    Recording alpha_plain, alpha, alpha_later;
    return alpha_later.job && widget(alpha_plain, 0, stamp, translucent) &&
        widget(alpha, cache, stamp, translucent) && same_pixels(alpha_plain, alpha) &&
        !fvm_movie_raster_retain_crop(alpha_later.job, cache, stamp);
}
}
#endif


/* EN: Run the detached pixel comparison with a real reusable cache.
 * RU: Сравнить независимые пиксели с рабочим кэшем. */
int main()
{
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    FVM_RasterCache *cache = fvm_raster_cache_create(0, true);
    const bool success = cache && verify(cache);
    fvm_raster_cache_release(cache);
    if (!success)
    {
        std::fputs("Opaque crop reuse differs from clipped replay\n", stderr);
        return 1;
    }
    std::puts("PASS opaque crop pixel parity, revision invalidation and translucent fallback");
#endif
    return 0;
}

/* Copyright (c) 2026 bhgv
 * EN: Build neighboring row masks on a separate worker, using no VM objects.
 * RU: Готовить растры соседних строк в отдельном потоке без объектов VM.
 */
#include "movie_raster_text_halo.hpp"
#include "../capi/text_layout_internal.hpp"

namespace
{
/* EN: Resolve the shaped cluster to the same byte-aligned range as foreground paint.
 * RU: Найти для кластера тот же байтовый диапазон, что и при выводе на экран. */
bool text_halo_cluster(const FVM_TextHaloInk *ink, size_t cluster)
{
    if (!ink)
    {
        return true;
    }
    size_t first = 0, end = ink->runs.size();
    while (first < end)
    {
        const size_t middle = first + (end - first) / 2;
        if (ink->runs[middle].last <= cluster)
        {
            first = middle + 1;
        }
        else
        {
            end = middle;
        }
    }
    return first < ink->runs.size() && ink->runs[first].first <= cluster;
}


/* EN: Capture one offscreen viewport using the same glyph clipping as the current one.
 * RU: Записать область за пределами экрана с тем же отсечением глифов, что и у видимой. */
FVM_Result text_halo_page(const FVM_TextHalo &job, const FVM_TextFieldScrollInfo &view, const FVM_TextHaloInk *ink)
{
    const FVM_PathBounds clip = {view.clip_x, view.clip_y, view.clip_x + view.clip_width, view.clip_y + view.clip_height};
    const double x = view.clip_x + job.line_shift + view.offset_x;
    const double y = view.clip_y + view.offset_y;
    const FVM_TextLayoutVisibleRange range = fvm_text_layout_visible_range(*job.layout, clip.y_min - y,
        clip.y_max - y, 0, 0);
    FVM_Path *path = 0;
    FVM_Result result = fvm_path_create(&path);
    OwnedPath owner(path);
    fvm_detail::vector<size_t> ends;
    for (size_t row = range.first_line; result == FVM_OK && row < range.end_line; ++row)
    {
        FVM_TextLayoutLine line;
        result = fvm_text_layout_line(job.layout, row, &line);
        const size_t first = fvm_path_count(path);
        for (size_t offset = 0; result == FVM_OK && offset < line.glyph_count; ++offset)
        {
            const size_t index = line.glyph_start + offset;
            FVM_TextLayoutGlyph glyph;
            result = fvm_text_layout_glyph(job.layout, index, &glyph);
            if (result == FVM_OK && text_halo_cluster(ink, glyph.shaped.cluster))
            {
                result = fvm_text_layout_append_glyph(job.layout, index, x, y, &clip, path);
            }
        }
        const size_t end = fvm_path_count(path);
        if (end != first)
        {
            ends.push_back(end);
        }
    }
    if (result == FVM_OK && !ends.empty())
    {
        FVM_RasterSurface bounds = {0, job.width, job.height, (size_t)job.width * 4U};
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        return fvm_paint_text_rows(job.cache, ends, path, job.world, view, transparent, job.antialias, 0, &bounds, true);
    }
    return result;
}


/* EN: Warm complete, detached pages. A declined page leaves foreground rendering available.
 * RU: Подготовить независимые страницы. При пропуске страницы остаётся штатная отрисовка. */
FVM_Result draw_text_halo(void *payload)
{
    const FVM_TextHalo &job = *static_cast<const FVM_TextHalo *>(payload);
    try
    {
        for (unsigned i = 0; i < job.count; ++i)
        {
            if (job.inks.empty())
            {
                text_halo_page(job, job.pages[i], 0);
            }
            else
            {
                for (size_t ink = 0; ink < job.inks.size(); ++ink)
                {
                    text_halo_page(job, job.pages[i], &job.inks[ink]);
                }
            }
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    return FVM_OK;
}


/* EN: Drop native references after the final use, including a superseded request.
 * RU: Освободить нативные ссылки после последнего использования, в том числе при замене запроса. */
void release_text_halo(void *payload)
{
    FVM_TextHalo *job = static_cast<FVM_TextHalo *>(payload);
    fvm_raster_cache_release(job->cache);
    fvm_text_layout_destroy(job->layout);
    delete job;
}
}


/* EN/RU: See movie_raster_text_halo.hpp. / См. movie_raster_text_halo.hpp. */
FVM_Result fvm_text_halo_submit(FVM_RenderQueue **queue, const FVM_TextHalo &source)
{
    if (!source.count || source.count > FVM_TEXT_HALO_PAGES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!*queue)
    {
        const FVM_Result result = fvm_render_queue_create(1, draw_text_halo, release_text_halo, queue);
        if (result != FVM_OK)
        {
            return result;
        }
    }

    fvm_text_halo_retire(*queue, false);
    FVM_TextHalo *job = 0;
    try
    {
        job = new FVM_TextHalo(source);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!fvm_text_layout_retain_for_render(*job->layout))
    {
        delete job;
        return FVM_OUT_OF_MEMORY;
    }
    fvm_raster_cache_retain(job->cache);
    const FVM_Result result = fvm_render_queue_submit(*queue, job);
    if (result != FVM_OK)
    {
        release_text_halo(job);
    }
    return result;
}


/* EN/RU: See movie_raster_text_halo.hpp. / См. movie_raster_text_halo.hpp. */
FVM_Result fvm_text_halo_retire(FVM_RenderQueue *queue, bool wait)
{
    void *payload = 0;
    FVM_Result rendered = FVM_OK;
    const FVM_Result result = fvm_render_queue_take(queue, &payload, &rendered, wait);
    if (result != FVM_OK)
    {
        return result;
    }
    release_text_halo(payload);
    return rendered;
}

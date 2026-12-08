/* Copyright (c) 2026 bhgv
 * EN: Replay exact immutable paint spans for the MovieClip debugger.
 * RU: Воспроизводить точные диапазоны неизменяемой записи отладчика MovieClip.
 */

/* EN/RU: See movie_raster_debug.hpp. / См. movie_raster_debug.hpp. */
void fvm_movie_raster_enable_debug(FVM_MovieRaster *job)
{
    job->record_clip_spans = true;
}


/* EN/RU: See movie_raster_debug.hpp. / См. movie_raster_debug.hpp. */
bool fvm_movie_raster_captures_clips(const FVM_MovieRaster *job)
{
    return job && job->record_clip_spans;
}


/* EN/RU: See movie_raster_debug.hpp. / См. movie_raster_debug.hpp. */
FVM_Result fvm_movie_raster_clip_span(FVM_MovieRaster *job, unsigned long id, size_t first)
{
    if (first == job->paints.size())
    {
        return FVM_OK;
    }
    if (sizeof(ClipPaintSpan) > max_recording_bytes - *job->budget_used)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const ClipPaintSpan span = {id, first, job->paints.size()};
    job->clip_spans.push_back(span);
    *job->budget_used += sizeof(span);
    return FVM_OK;
}


/* EN: Find an outer paint span, descending through native effect layers.
 * RU: Найти внешний диапазон, включая вложенные нативные слои эффектов. */
static const FVM_MovieRaster *find_clip_span(const FVM_MovieRaster &job, unsigned long id, const ClipPaintSpan *&span)
{
    for (size_t i = job.clip_spans.size(); i > 0; --i)
    {
        if (job.clip_spans[i - 1].id == id)
        {
            span = &job.clip_spans[i - 1];
            return &job;
        }
    }
    for (size_t i = job.paints.size(); i > 0; --i)
    {
        const Paint &paint = *job.paints[i - 1];
        if (paint.kind == Group)
        {
            const FVM_MovieRaster *owner = find_clip_span(*paint.group->content, id, span);
            if (owner)
            {
                return owner;
            }
        }
    }
    return 0;
}


/* EN/RU: See movie_raster_debug.hpp. / См. movie_raster_debug.hpp. */
FVM_Result fvm_movie_raster_draw_clip(const FVM_MovieRaster *job, unsigned long id, int dx, int dy,
    FVM_RasterSurface *surface, FVM_RasterColor background)
{
    if (!job || !id || !surface || !surface->pixels || !surface->width || !surface->height ||
        surface->width > job->width || surface->height > job->height || surface->stride < (size_t)surface->width * 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const ClipPaintSpan *span = 0;
    const FVM_MovieRaster *owner = find_clip_span(*job, id, span);
    if (!owner)
    {
        return FVM_NOT_FOUND;
    }
    try
    {
        clear(surface, background);
        FVM_Result result = FVM_OK;
        for (size_t i = span->first; i < span->end && result == FVM_OK; ++i)
        {
            result = draw(*owner->paints[i], surface, dx, dy, 0, owner->isolated);
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}

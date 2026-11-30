/* Copyright (c) 2026 bhgv
 * EN: Rasterize bounded pane tiles on the worker during desktop presentation.
 * RU: Растеризовать ограниченные плитки панелей в рабочем потоке при показе desktop.
 */
namespace
{
const size_t max_pane_tiles_bytes = 32U * 1024U * 1024U; /* Per-recording cache budget. */


/* EN: Render one bounded pane range into an owned transparent tile, or release it on failure.
 * RU: Нарисовать диапазон панели в собственной прозрачной плитке и освободить её при ошибке. */
PaneTile *raster_pane(const FVM_MovieRaster &job, const RasterMark &mark)
{
    PaneTile *tile = new (std::nothrow) PaneTile;
    if (!tile)
    {
        return 0;
    }
    try
    {
        tile->mark = mark;
        tile->plane.allocate(mark.w, mark.h);
        for (size_t i = mark.first; i < mark.end; ++i)
        {
            if (draw(*job.paints[i], &tile->plane.surface, -mark.x, -mark.y) != FVM_OK)
            {
                delete tile;
                return 0;
            }
        }
    }
    catch (const std::bad_alloc &)
    {
        delete tile;
        return 0;
    }
    return tile;
}

/* EN: Populate bounded painter-ordered tile ranges on first worker presentation.
 * RU: При первом показе собрать ограниченные диапазоны в порядке рисования. */
void prepare_pane_tiles(FVM_MovieRaster &job, size_t table_first, size_t table_end)
{
    try
    {
        job.panes.reserve(job.marks.size());
    }
    catch (const std::bad_alloc &)
    {
        return;
    }
    size_t budget = max_pane_tiles_bytes;
    size_t consumed = table_first;
    for (size_t i = 0; i < job.marks.size(); ++i)
    {
        const RasterMark &mark = job.marks[i];
        const size_t bytes = (size_t)mark.w * mark.h * 4;
        if (mark.key > 0 && bytes && bytes <= budget &&
            mark.first >= consumed && mark.first < mark.end && mark.end <= table_end)
        {
            PaneTile *tile = raster_pane(job, mark);
            if (tile)
            {
                job.panes.push_back(tile);
                consumed = mark.end;
                budget -= bytes;
            }
        }
    }
}
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_draw_desktop(FVM_MovieRaster *job, FVM_RasterSurface *surface)
{
    if (!job || !surface || !surface->pixels || surface->width != job->width || surface->height != job->height ||
        surface->stride < (size_t)surface->width * 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t table_first = 0, table_end = 0;
    for (size_t i = 0; i < job->marks.size(); ++i)
    {
        if (job->marks[i].key == -1)
        {
            table_first = job->marks[i].first;
            table_end = job->marks[i].end;
            break;
        }
    }
    if (!table_end)
    {
        return fvm_movie_raster_draw(job, surface);
    }
    try
    {
        // Marks are captured in subtree completion order. Only nonoverlapping ranges
        // inside the table can replace the matching painter commands.
        // Метки идут в порядке окончания поддеревьев. Заменяем только непересекающиеся
        // диапазоны команд внутри стола.
        if (job->panes.empty())
        {
            prepare_pane_tiles(*job, table_first, table_end);
        }
        clear(surface, job->background);
        size_t cached = 0;
        for (size_t i = 0; i < job->paints.size(); ++i)
        {
            if (cached < job->panes.size() && job->panes[cached]->mark.first == i)
            {
                const PaneTile &tile = *job->panes[cached++];
                fvm_raster_over(surface, &tile.plane.surface, tile.mark.x, tile.mark.y);
                i = tile.mark.end - 1;
            }
            else
            {
                FVM_Result result = draw(*job->paints[i], surface);
                if (result != FVM_OK)
                {
                    return result;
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

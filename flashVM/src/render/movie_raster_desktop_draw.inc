/* Copyright (c) 2026 bhgv
 * EN: Draw and profile a detached frame from desktop tiles and fixed layers.
 * RU: Отрисовывать и измерять независимый кадр из плиток стола и неподвижных слоёв.
 */

namespace
{
/* EN: Record one optional worker phase without touching the clock in normal replay.
 * RU: Засечь фазу рабочего потока, обращаясь к часам только при профилировании. */
double desktop_stamp(bool enabled)
{
    double sample = 0;
    if (enabled)
    {
        fvm_port_monotonic_ms(&sample);
    }
    return sample;
}


/* EN: Save elapsed milliseconds and return the next phase's start.
 * RU: Сохранить прошедшее время и вернуть начало следующей фазы. */
double desktop_elapsed(double start, double *elapsed)
{
    const double end = desktop_stamp(elapsed != 0);
    if (elapsed && end >= start)
    {
        *elapsed = end - start;
    }
    return end;
}
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_draw_desktop_profiled(FVM_MovieRaster *job, FVM_RasterSurface *surface,
    FVM_DesktopRasterStats *stats)
{
    const double start = desktop_stamp(stats != 0);
    if (stats)
    {
        stats->raster_ms = 0;
        stats->compose_ms = 0;
    }
    if (!job || !surface || !surface->pixels || surface->width != job->width || surface->height != job->height ||
        surface->stride < (size_t)surface->width * 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (job->preview_tile)
    {
        try
        {
            const FVM_Result result = draw_desktop_overlay(*job, surface);
            desktop_elapsed(start, stats ? &stats->raster_ms : 0);
            return result;
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    if (job->desktop)
    {
        copy_desktop_base(job->desktop->stage.surface, surface);
        compose_desktop_panes(*job, 0, job->panes.size(), 0, surface);
        compose_desktop_front(*job->desktop, surface, 0, 0);
        desktop_elapsed(start, stats ? &stats->compose_ms : 0);
        return FVM_OK;
    }
    size_t table_first = 0, table_end = 0, fixed_first = job->paints.size();
    size_t floating_first = job->paints.size();
    for (size_t i = 0; i < job->marks.size(); ++i)
    {
        const RasterMark &mark = job->marks[i];
        if (mark.key == FVM_DESKTOP_RASTER_FIXED && fixed_first == job->paints.size())
        {
            fixed_first = mark.first;
        }
        if (mark.key == FVM_DESKTOP_RASTER_FLOATING && floating_first == job->paints.size())
        {
            floating_first = mark.first;
        }
        if (mark.key == FVM_DESKTOP_RASTER_WINDOWS)
        {
            table_first = mark.first;
            table_end = mark.end;
            break;
        }
    }
    if (!table_end || has_display_effects(*job))
    {
        const FVM_Result result = fvm_movie_raster_draw(job, surface);
        desktop_elapsed(start, stats ? &stats->raster_ms : 0);
        return result;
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
            if (!job->project_rows)
            {
                prepare_project_rows(*job, table_end);
            }
            job->desktop = desktop_planes(*job, table_first, table_end);
            while (job->movable_panes < job->panes.size() &&
                job->panes[job->movable_panes]->mark.end <= fixed_first)
            {
                ++job->movable_panes;
            }
            while (job->floating_start < job->movable_panes &&
                job->panes[job->floating_start]->mark.first < floating_first)
            {
                ++job->floating_start;
            }
        }
        if (job->desktop)
        {
            const double compose = desktop_elapsed(start, stats ? &stats->raster_ms : 0);
            copy_desktop_base(job->desktop->stage.surface, surface);
            compose_desktop_panes(*job, 0, job->panes.size(), 0, surface);
            compose_desktop_front(*job->desktop, surface, 0, 0);
            desktop_elapsed(compose, stats ? &stats->compose_ms : 0);
            return FVM_OK;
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
    desktop_elapsed(start, stats ? &stats->raster_ms : 0);
    return FVM_OK;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_draw_desktop(FVM_MovieRaster *job, FVM_RasterSurface *surface)
{
    return fvm_movie_raster_draw_desktop_profiled(job, surface, 0);
}

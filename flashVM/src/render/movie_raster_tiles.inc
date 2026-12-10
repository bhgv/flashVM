/* Copyright (c) 2026 bhgv
 * EN: Rasterize bounded pane tiles on the worker during desktop presentation.
 * RU: Растеризовать ограниченные плитки панелей в рабочем потоке при показе desktop.
 */
namespace
{
const size_t max_pane_tiles_bytes = 32U * 1024U * 1024U; /* Per-recording cache budget. */
const size_t max_desktop_planes_bytes = 32U * 1024U * 1024U; /* Additional fixed-layer budget. */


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
        tile->hidden = false;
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


/* EN: Build fixed pixel layers when every table command belongs to a movable
 * pane tile. An incomplete cache leaves the original painter path available.
 * RU: Построить неподвижные слои, если все команды стола входят в плитки
 * подвижных окон. При неполном кэше можно исполнить исходные команды. */
DesktopPlanes *desktop_planes(const FVM_MovieRaster &job, size_t first, size_t end)
{
    const size_t bytes = (size_t)job.width * job.height * 8;
    if (job.panes.empty() || bytes > max_desktop_planes_bytes)
    {
        return 0;
    }
    size_t cursor = first;
    for (size_t i = 0; i < job.panes.size(); ++i)
    {
        const RasterMark &mark = job.panes[i]->mark;
        if (mark.first != cursor)
        {
            return 0;
        }
        cursor = mark.end;
    }
    if (cursor != end)
    {
        return 0;
    }
    DesktopPlanes *planes = new (std::nothrow) DesktopPlanes;
    if (!planes)
    {
        return 0;
    }
    FVM_Result result = FVM_OK;
    try
    {
        planes->stage.allocate(job.width, job.height);
        planes->front.allocate(job.width, job.height);
        clear(&planes->stage.surface, job.background);
        for (size_t i = 0; i < first && result == FVM_OK; ++i)
        {
            result = draw(*job.paints[i], &planes->stage.surface);
        }
        for (size_t i = end; i < job.paints.size() && result == FVM_OK; ++i)
        {
            result = draw(*job.paints[i], &planes->front.surface);
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result != FVM_OK)
    {
        delete planes;
        return 0;
    }
    return planes;
}


/* EN: Copy a packed native base into a same-sized raster with any valid pitch.
 * RU: Скопировать упакованный базовый слой в растр того же размера с допустимым шагом. */
void copy_desktop_base(const FVM_RasterSurface &base, FVM_RasterSurface *target)
{
    for (unsigned row = 0; row < target->height; ++row)
    {
        std::memcpy(target->pixels + row * target->stride, base.pixels + row * base.stride, base.stride);
    }
}


/* EN: Draw the currently visible tiles in order. A nonzero omitted key is the
 * pane being dragged. left and top locate a cropped target in stage pixels.
 * RU: Собрать видимые плитки в порядке глубины. Ненулевой ключ исключает
 * захваченную панель. left и top задают начало обрезанного растра на сцене. */
void compose_desktop_panes(const FVM_MovieRaster &job, size_t first, size_t end,
    unsigned omitted, FVM_RasterSurface *target, int left = 0, int top = 0)
{
    for (size_t i = first; i < end; ++i)
    {
        const PaneTile &tile = *job.panes[i];
        if (!tile.hidden && (unsigned)tile.mark.key != omitted)
        {
            fvm_raster_over(target, &tile.plane.surface, tile.mark.x - left, tile.mark.y - top);
        }
    }
}
}



namespace
{


/* EN: Detect layers that need the full-sized backdrop or filter output.
 * RU: Найти слои, которым нужен полный фон или вывод фильтров. */
bool has_display_effects(const FVM_MovieRaster &job)
{
    for (size_t index = 0; index < job.paints.size(); ++index)
    {
        const PaintGroup *group = job.paints[index]->group;
        if (group && (group->masks.empty() || has_display_effects(*group->content)))
        {
            return true;
        }
    }
    return false;
}
}

#include "movie_raster_overlay.inc"

/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_draw_desktop(FVM_MovieRaster *job, FVM_RasterSurface *surface)
{
    if (!job || !surface || !surface->pixels || surface->width != job->width || surface->height != job->height ||
        surface->stride < (size_t)surface->width * 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (job->preview_tile)
    {
        try
        {
            return draw_desktop_overlay(*job, surface);
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OUT_OF_MEMORY;
        }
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
    if (!table_end)
    {
        return fvm_movie_raster_draw(job, surface);
    }
    if (has_display_effects(*job))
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
            copy_desktop_base(job->desktop->stage.surface, surface);
            compose_desktop_panes(*job, 0, job->panes.size(), 0, surface);
            fvm_raster_over(surface, &job->desktop->front.surface, 0, 0);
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
    return FVM_OK;
}

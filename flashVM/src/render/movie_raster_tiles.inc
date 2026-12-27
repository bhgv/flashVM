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
PaneTile *raster_pane(const FVM_MovieRaster &job, const RasterMark &mark, bool parallel_text = true)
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
        if (mark.end == mark.first + 1 && job.paints[mark.first]->kind == FrozenPane)
        {
            tile->plane.retain(*job.paints[mark.first]->frozen);
            return tile;
        }
        tile->plane.allocate(mark.w, mark.h);
        for (size_t i = mark.first; i < mark.end; ++i)
        {
            if (draw(*job.paints[i], &tile->plane.surface, -mark.x, -mark.y, 0, false, 0, parallel_text) != FVM_OK)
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

#ifdef RENDER_JOBS
#define FVM_DESKTOP_PANE_RASTER_WORKERS 4U /* Maximum parallel panes in one detached batch. */


/* EN: Borrow nonoverlapping command ranges and give each worker its own tile slot.
 * RU: Заимствовать непересекающиеся диапазоны команд и выделить отдельный слот каждому потоку. */
struct PaneRasterBatch
{
    const FVM_MovieRaster *recording; /* Frozen source, alive until every worker joins. */
    const RasterMark *marks[FVM_DESKTOP_PANE_RASTER_WORKERS]; /* Candidates in painter order. */
    unsigned dirty[FVM_DESKTOP_PANE_RASTER_WORKERS]; /* Map worker indices to dirty pane slots. */
    PaneTile *tiles[FVM_DESKTOP_PANE_RASTER_WORKERS]; /* Exclusive worker outputs. */
    bool completed[FVM_DESKTOP_PANE_RASTER_WORKERS]; /* Distinguish a failed tile from a missed job. */
    bool parallel_text; /* Allow a single pane to use the row workers directly. */
};


/* EN: Rasterize one independent pane. Runs without access to the VM heap.
 * RU: Растеризовать одну независимую панель без доступа к куче VM. */
void raster_pane_task(void *userdata, unsigned worker_index)
{
    PaneRasterBatch &batch = *static_cast<PaneRasterBatch *>(userdata);
    const unsigned index = batch.dirty[worker_index];
    batch.tiles[index] = raster_pane(*batch.recording, *batch.marks[index], batch.parallel_text);
    batch.completed[index] = true;
}


/* EN: Admit panes in painter order, rasterize a bounded batch, then publish
 * it in order. Failed tiles remain as original commands for ordinary replay.
 * RU: Выбирать панели в порядке рисования, параллельно строить ограниченный
 * пакет и публиковать его в том же порядке. При ошибке остаются исходные команды. */
void raster_panes_parallel(FVM_MovieRaster &job, size_t table_first, size_t table_end)
{
    size_t index = 0, budget = max_pane_tiles_bytes, consumed = table_first;
    while (index < job.marks.size())
    {
        PaneRasterBatch batch = {};
        batch.recording = &job;
        unsigned count = 0;
        unsigned dirty_count = 0;
        size_t available = budget, next = consumed;
        while (index < job.marks.size() && count < FVM_DESKTOP_PANE_RASTER_WORKERS)
        {
            const RasterMark &mark = job.marks[index++];
            const size_t bytes = (size_t)mark.w * mark.h * 4;
            if (mark.key > 0 && bytes && bytes <= available &&
                mark.first >= next && mark.first < mark.end && mark.end <= table_end)
            {
                batch.marks[count] = &mark;
                if (mark.end == mark.first + 1 && job.paints[mark.first]->kind == FrozenPane)
                {
                    batch.tiles[count] = raster_pane(job, mark);
                }
                else
                {
                    batch.dirty[dirty_count++] = count;
                }
                ++count;
                available -= bytes;
                next = mark.end;
            }
        }
        batch.parallel_text = dirty_count == 1;
        if (dirty_count)
        {
            fvm_render_jobs_run(dirty_count, FVM_DESKTOP_PANE_RASTER_WORKERS, raster_pane_task, &batch);
        }
        for (unsigned i = 0; i < dirty_count; ++i)
        {
            if (!batch.completed[batch.dirty[i]])
            {
                raster_pane_task(&batch, i);
            }
        }
        for (unsigned i = 0; i < count; ++i)
        {
            if (PaneTile *tile = batch.tiles[i])
            {
                job.panes.push_back(tile);
                consumed = tile->mark.end;
                budget -= (size_t)tile->mark.w * tile->mark.h * 4;
            }
        }
    }
}
#endif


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
#ifdef RENDER_JOBS
    raster_panes_parallel(job, table_first, table_end);
#else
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
#endif
}


/* EN: Paint one fixed range into a full plane or the cropped outline tile.
 * RU: Записать неподвижный диапазон в слой или в обрезанную плитку рамки. */
FVM_Result paint_fixed_plane(const FVM_MovieRaster &job, size_t first, size_t end,
    RasterPlane &plane, unsigned width, unsigned height, int left = 0, int top = 0)
{
    plane.allocate(width, height);
    for (size_t i = first; i < end; ++i)
    {
        const FVM_Result status = draw(*job.paints[i], &plane.surface, -left, -top);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}


/* EN: Freeze foreground bands once, keeping a small independent outline for future scrolling.
 * RU: Один раз собрать неподвижные слои, сохранив рамку отдельно для прокрутки. */
FVM_Result make_desktop_front(const FVM_MovieRaster &job, size_t first, DesktopPlanes &planes)
{
    const RasterMark *table, *outline;
    int box[4];
    if ((size_t)job.width * job.height * 12 > max_desktop_planes_bytes ||
        !camera_marks(job, &table, &outline) || outline->first < first ||
        !camera_indicator_bounds(job, outline->first, outline->end, box))
    {
        return paint_fixed_plane(job, first, job.paints.size(), planes.front, job.width, job.height);
    }
    planes.origin_x = table->left;
    planes.origin_y = table->top;
    planes.outline_x = box[0];
    planes.outline_y = box[1];
    FVM_Result status = paint_fixed_plane(job, first, outline->first, planes.rail, job.width, job.height);
    if (status == FVM_OK && box[0] < box[2] && box[1] < box[3])
    {
        status = paint_fixed_plane(job, outline->first, outline->end, planes.outline,
            box[2] - box[0], box[3] - box[1], box[0], box[1]);
    }
    if (status == FVM_OK && outline->end < job.paints.size())
    {
        status = paint_fixed_plane(job, outline->end, job.paints.size(), planes.cover, job.width, job.height);
    }
    return status;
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
        clear(&planes->stage.surface, job.background);
        for (size_t i = 0; i < first && result == FVM_OK; ++i)
        {
            result = draw(*job.paints[i], &planes->stage.surface);
        }
        if (result == FVM_OK)
        {
            result = make_desktop_front(job, end, *planes);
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


/* EN: Composite fixed chrome over a full raster or a crop at (left, top).
 * RU: Наложить неподвижные элементы на кадр или вырезку с началом (left, top). */
void compose_desktop_front(const DesktopPlanes &planes, FVM_RasterSurface *target, int left, int top)
{
    if (planes.front.surface.pixels)
    {
        fvm_raster_over(target, &planes.front.surface, -left, -top);
        return;
    }
    fvm_raster_over(target, &planes.rail.surface, -left, -top);
    if (planes.outline.surface.pixels)
    {
        fvm_raster_over(target, &planes.outline.surface, planes.outline_x - left, planes.outline_y - top);
    }
    if (planes.cover.surface.pixels)
    {
        fvm_raster_over(target, &planes.cover.surface, -left, -top);
    }
}


/* EN: Share the adopted fixed pixels with an independent recording.
 * RU: Передать независимой записи ссылки на готовые неподвижные пиксели. */
void retain_desktop_front(DesktopPlanes &target, const DesktopPlanes &source)
{
    if (source.front.surface.pixels)
    {
        target.front.retain(source.front);
        return;
    }
    target.rail.retain(source.rail);
    if (source.cover.surface.pixels)
    {
        target.cover.retain(source.cover);
    }
    if (source.outline.surface.pixels)
    {
        target.outline.retain(source.outline);
    }
    target.outline_x = source.outline_x;
    target.outline_y = source.outline_y;
    target.origin_x = source.origin_x;
    target.origin_y = source.origin_y;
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

/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
bool fvm_movie_raster_retained_compatible(const FVM_MovieRaster *job)
{
    return !job->reused_panes || !has_display_effects(*job);
}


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


#include "movie_raster_overlay.inc"
#include "movie_raster_ink.inc"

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

/* Copyright (c) 2026 bhgv
 * EN: Retain immutable display panes before descending into their paint trees.
 * RU: Удерживать неизменяемые панели до спуска по дереву отрисовки.
 */
namespace
{
/* EN: Calculate the device-space tile and hit geometry from this capture's transform.
 * RU: Рассчитать экранную плитку и область попадания по преобразованию этой записи. */
bool raster_mark(RasterMark &mark, int key, size_t first, size_t end, const FVM_Affine &world,
    double width, double height, double header)
{
    RasterMark next = {};
    next.key = key;
    next.first = first;
    next.end = end;
    next.left = world.x0;
    next.top = world.y0;
    next.width = width * world.xx;
    next.height = height * world.yy;
    next.header = header * world.yy;
    next.scale = world.xx;
    if (key > 0)
    {
        if (world.xy || world.yx || !(next.width > 0 && next.width < 4088 && next.height > 0 && next.height < 4088) ||
            !(world.x0 >= -4096 && world.x0 <= 4096 && world.y0 >= -4096 && world.y0 <= 4096))
        {
            return false;
        }
        next.x = (int)std::floor(world.x0) - 2;
        next.y = (int)std::floor(world.y0) - 2;
        next.w = (unsigned)(std::ceil(world.x0 + next.width) + 2 - next.x);
        next.h = (unsigned)(std::ceil(world.y0 + next.height) + 2 - next.y);
    }
    mark = next;
    return true;
}


/* EN: Accept only isolated panes with unchanged raster inputs and integer repositioning.
 * RU: Принимать только независимые панели с прежними параметрами растра и целым сдвигом. */
bool same_retained_pane(const RasterMark &old, const RasterMark &next, const FVM_DesktopPaneStamp &stamp)
{
    return old.key == next.key && old.stamp.identity == stamp.identity && old.stamp.revision == stamp.revision &&
        old.stamp.quality == stamp.quality &&
        old.w == next.w && old.h == next.h && old.width == next.width && old.height == next.height &&
        old.header == next.header && old.scale == next.scale &&
        next.left - old.left == next.x - old.x && next.top - old.top == next.y - old.y &&
        std::memcmp(old.stamp.multiply, stamp.multiply, sizeof(stamp.multiply)) == 0 &&
        std::memcmp(old.stamp.add, stamp.add, sizeof(stamp.add)) == 0;
}


/* EN: Permit normal paint and locally generated rectangular clips in a pane's range.
 * RU: Разрешить обычное рисование и локальные прямоугольные маски в диапазоне окна. */
bool local_pane_paints(const FVM_MovieRaster &job, size_t first, size_t end)
{
    for (size_t i = first; i < end; ++i)
    {
        const PaintGroup *group = job.paints[i]->group;
        if (group && (!group->cropped || !local_pane_paints(*group->content, 0, group->content->paints.size())))
        {
            return false;
        }
    }
    return true;
}


/* EN: Keep a single immutable bitmap command at this exact painter position.
 * RU: Записать одну команду с неизменяемым растром в текущей позиции рисования. */
bool append_frozen_pane(FVM_MovieRaster &job, const PaneTile &tile, const RasterMark &mark)
{
    if (sizeof(Paint) + sizeof(RasterPlane) > max_recording_bytes - *job.budget_used)
    {
        return false;
    }
    Paint *paint = new (std::nothrow) Paint;
    if (!paint)
    {
        return false;
    }
    paint->frozen = new (std::nothrow) RasterPlane;
    if (!paint->frozen)
    {
        delete paint;
        return false;
    }
    paint->kind = FrozenPane;
    paint->frozen_x = mark.x;
    paint->frozen_y = mark.y;
    paint->frozen->retain(tile.plane);
    try
    {
        job.paints.push_back(paint);
        job.marks.push_back(mark);
    }
    catch (const std::bad_alloc &)
    {
        if (job.paints.size() == mark.end)
        {
            job.paints.pop_back();
        }
        delete paint;
        return false;
    }
    *job.budget_used += sizeof(Paint) + sizeof(RasterPlane);
    ++job.reused_panes;
    if (mark.key == FVM_DESKTOP_RASTER_PROJECT_ROWS)
    {
        job.reused_project_rows = true;
    }
    return true;
}
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
void fvm_movie_raster_capture_policy(FVM_MovieRaster *job, const FVM_DesktopCapture *capture)
{
    job->capture = capture;
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
void fvm_movie_raster_pane_cache(FVM_MovieRaster *job, FVM_RasterCache *cache)
{
    if (cache && !job->pane_cache)
    {
        fvm_raster_cache_retain(cache);
        job->pane_cache = cache;
    }
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
bool fvm_movie_raster_tracks_pane(const FVM_MovieRaster *job)
{
    return job && job->capture;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" size_t fvm_movie_raster_reused_panes(const FVM_MovieRaster *job)
{
    return job ? job->reused_panes : 0;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_raster_reused_project_rows(const FVM_MovieRaster *job)
{
    return job && job->reused_project_rows;
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
bool fvm_movie_raster_retain_pane(FVM_MovieRaster *job, int key, const FVM_Affine &world,
    double width, double height, double header, const FVM_DesktopPaneStamp &stamp)
{
    if (!job || !job->capture || key <= 0 || !stamp.identity)
    {
        return false;
    }
    const FVM_DesktopCapture &policy = *job->capture;
    const FVM_MovieRaster *base = policy.base;
    if (!base || !base->desktop || base->width != job->width || base->height != job->height)
    {
        return false;
    }
    if (policy.clean_keys)
    {
        size_t certified = 0;
        while (certified < policy.clean_count && policy.clean_keys[certified] != (unsigned)key)
        {
            ++certified;
        }
        if (certified == policy.clean_count)
        {
            return false;
        }
    }
    for (size_t i = 0; i < policy.dirty_count; ++i)
    {
        if ((unsigned)key == policy.dirty_keys[i])
        {
            return false;
        }
    }
    RasterMark mark;
    const size_t first = job->paints.size();
    if (!raster_mark(mark, key, first, first + 1, world, width, height, header))
    {
        return false;
    }
    mark.stamp = stamp;
    if (key == FVM_DESKTOP_RASTER_PROJECT_ROWS)
    {
        const PaneTile *tile = base->project_rows;
        return tile && tile->plane.surface.pixels && same_retained_pane(tile->mark, mark, stamp) &&
            append_frozen_pane(*job, *tile, mark);
    }
    for (size_t i = 0; i < base->panes.size(); ++i)
    {
        const PaneTile &tile = *base->panes[i];
        if (!tile.hidden && !tile.stroke && i + 1 != base->preview_tile && tile.plane.surface.pixels &&
            same_retained_pane(tile.mark, mark, stamp))
        {
            return append_frozen_pane(*job, tile, mark);
        }
    }
    return false;
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
void fvm_movie_raster_mark_pane(FVM_MovieRaster *job, int key, size_t first, const FVM_Affine &world,
    double width, double height, double header, const FVM_DesktopPaneStamp &stamp)
{
    RasterMark mark;
    if (raster_mark(mark, key, first, job->paints.size(), world, width, height, header))
    {
        mark.stamp = stamp;
        if (mark.stamp.identity && !local_pane_paints(*job, first, mark.end))
        {
            mark.stamp.identity = 0;
        }
        job->marks.push_back(mark);
    }
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
void fvm_movie_raster_mark(FVM_MovieRaster *job, int key, size_t first, const FVM_Affine &world,
    double width, double height, double header)
{
    const FVM_DesktopPaneStamp none = {};
    fvm_movie_raster_mark_pane(job, key, first, world, width, height, header, none);
}

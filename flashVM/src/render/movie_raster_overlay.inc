/* Copyright (c) 2026 bhgv
 * EN: Composite a detached transient clip over a complete desktop tile cache.
 * RU: Наложить независимый временный клип на полный кэш плиток desktop.
 */


/* EN: Restore the pane rectangle from the frozen stage and composite intersecting
 * layers in painter order. Pixels outside the rectangle already match the base.
 * RU: Восстановить прямоугольник панели из фона и наложить пересекающиеся слои
 * в порядке рисования. Пиксели снаружи уже соответствуют базовому кадру. */
static void patch_desktop_overlay(const FVM_MovieRaster &job, const RasterMark &mark, FVM_RasterSurface *surface)
{
    const int left = std::max(0, mark.x);
    const int top = std::max(0, mark.y);
    const int right = std::min((int)surface->width, mark.x + (int)mark.w);
    const int bottom = std::min((int)surface->height, mark.y + (int)mark.h);
    if (left >= right || top >= bottom)
    {
        return;
    }
    FVM_RasterSurface region = *surface;
    region.pixels += (size_t)top * surface->stride + (size_t)left * 4;
    region.width = (unsigned)(right - left);
    region.height = (unsigned)(bottom - top);
    const FVM_RasterSurface &stage = job.desktop->stage.surface;
    for (unsigned row = 0; row < region.height; ++row)
    {
        std::memcpy(region.pixels + row * region.stride,
            stage.pixels + (row + (unsigned)top) * stage.stride + (size_t)left * 4, (size_t)region.width * 4);
    }
    compose_desktop_panes(job, 0, job.panes.size(), 0, &region, left, top);
    fvm_raster_over(&region, &job.desktop->front.surface, -left, -top);
}


/* EN: Paint one changed tile. Recompose its rectangle if the surface still
 * contains matching desktop pixels, or compose the whole desktop otherwise.
 * RU: Нарисовать изменённую плитку. При совпадении предыдущего кадра обновить
 * только её прямоугольник, иначе собрать весь рабочий стол. */
static FVM_Result draw_desktop_overlay(FVM_MovieRaster &job, FVM_RasterSurface *surface, bool retained = false)
{
    PaneTile &tile = *job.panes[job.preview_tile - 1];
    tile.plane.allocate(tile.mark.w, tile.mark.h);
    if (tile.base.surface.pixels)
    {
        copy_desktop_base(tile.base.surface, &tile.plane.surface);
    }
    for (size_t i = 0; i < job.paints.size(); ++i)
    {
        FVM_Result result = draw(*job.paints[i], &tile.plane.surface, -tile.mark.x, -tile.mark.y);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (retained)
    {
        patch_desktop_overlay(job, tile.mark, surface);
    }
    else
    {
        copy_desktop_base(job.desktop->stage.surface, surface);
        compose_desktop_panes(job, 0, job.panes.size(), 0, surface);
        fvm_raster_over(surface, &job.desktop->front.surface, 0, 0);
    }
    return FVM_OK;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_patch_desktop(FVM_MovieRaster *job, FVM_RasterSurface *surface)
{
    if (!job || !job->preview_tile || !surface || !surface->pixels || surface->width != job->width ||
        surface->height != job->height || surface->stride < (size_t)surface->width * 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        return draw_desktop_overlay(*job, surface, true);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN: Admit replacement only when a marked pane still occupies the same tile.
 * RU: Допустить замену только при совпадении экранной плитки отмеченной панели. */
static bool matching_pane(const FVM_MovieRaster &recording, const RasterMark &prior)
{
    if (recording.marks.size() != 1)
    {
        return false;
    }
    const RasterMark &mark = recording.marks[0];
    return mark.key == prior.key && mark.first == 0 && mark.end == recording.paints.size() &&
        mark.x == prior.x && mark.y == prior.y && mark.w == prior.w && mark.h == prior.h &&
        mark.left == prior.left && mark.top == prior.top && mark.width == prior.width &&
        mark.height == prior.height && mark.header == prior.header && mark.scale == prior.scale;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_raster_overlay_backdrop(FVM_MovieRaster *overlay, const FVM_MovieRaster *base,
    unsigned key, int replace)
{
    if (!overlay || !base || !base->desktop || overlay->width != base->width || overlay->height != base->height)
    {
        return 0;
    }
    const size_t count = base->panes.size();
    size_t selected = count;
    for (size_t i = 0; i < count; ++i)
    {
        const PaneTile &tile = *base->panes[i];
        if ((unsigned)tile.mark.key == key)
        {
            if (selected != count || tile.hidden)
            {
                return 0;
            }
            selected = i;
        }
    }
    if (selected == count || (replace ? !matching_pane(*overlay, base->panes[selected]->mark) : !overlay->marks.empty()))
    {
        return 0;
    }
    try
    {
        overlay->panes.reserve(count);
        overlay->desktop = new DesktopPlanes;
        overlay->desktop->stage.retain(base->desktop->stage);
        overlay->desktop->front.retain(base->desktop->front);
        for (size_t i = 0; i < count; ++i)
        {
            const PaneTile &prior = *base->panes[i];
            PaneTile *tile = new PaneTile;
            tile->mark = prior.mark;
            tile->hidden = prior.hidden;
            if (i == selected)
            {
                if (!replace)
                {
                    const RasterPlane &fixed = prior.base.surface.pixels ? prior.base : prior.plane;
                    tile->base.retain(fixed);
                }
            }
            else
            {
                tile->plane.retain(prior.plane);
            }
            overlay->panes.push_back(tile);
        }
        overlay->movable_panes = base->movable_panes;
        overlay->floating_start = base->floating_start;
        overlay->preview_tile = selected + 1;
        return 1;
    }
    catch (const std::bad_alloc &)
    {
        return 0;
    }
}

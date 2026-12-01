/* Copyright (c) 2026 bhgv
 * EN: Composite a detached transient clip over a complete desktop tile cache.
 * RU: Наложить независимый временный клип на полный кэш плиток desktop.
 */


/* EN: Draw only the copied overlay on the retained pane base, then compose.
 * RU: Нарисовать только копию наложения на сохранённой панели и собрать кадр. */
static FVM_Result draw_desktop_overlay(FVM_MovieRaster &job, FVM_RasterSurface *surface)
{
    PaneTile &tile = *job.panes[job.preview_tile - 1];
    tile.plane.allocate(tile.mark.w, tile.mark.h);
    copy_desktop_base(tile.base.surface, &tile.plane.surface);
    for (size_t i = 0; i < job.paints.size(); ++i)
    {
        FVM_Result result = draw(*job.paints[i], &tile.plane.surface, -tile.mark.x, -tile.mark.y);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    copy_desktop_base(job.desktop->stage.surface, surface);
    compose_desktop_panes(job, 0, surface);
    fvm_raster_over(surface, &job.desktop->front.surface, 0, 0);
    return FVM_OK;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_raster_overlay_backdrop(FVM_MovieRaster *overlay, const FVM_MovieRaster *base, unsigned key)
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
    if (selected == count)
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
                const RasterPlane &fixed = prior.base.surface.pixels ? prior.base : prior.plane;
                tile->base.retain(fixed);
            }
            else
            {
                tile->plane.retain(prior.plane);
            }
            overlay->panes.push_back(tile);
        }
        overlay->preview_tile = selected + 1;
        return 1;
    }
    catch (const std::bad_alloc &)
    {
        return 0;
    }
}

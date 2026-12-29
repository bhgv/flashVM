/* Copyright (c) 2026 bhgv
 * EN: Adopt the displayed camera using cached pane pixels and moved hit bounds.
 * RU: Принять показанную камеру из кэша окон и сдвинутых границ ввода.
 */


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_MovieRaster *fvm_movie_camera_settle(const FVM_MovieCamera *camera,
    const FVM_MovieRaster *indicator, double x, double y)
{
    if (!camera || !camera->bounded || !indicator)
    {
        return 0;
    }
    const FVM_MovieRaster &base = *camera->base;
    FVM_MovieRaster *settled = fvm_movie_raster_create(base.width, base.height, base.background);
    if (!settled)
    {
        return 0;
    }
    try
    {
        fvm_movie_raster_pane_cache(settled, base.pane_cache);
        settled->desktop = new DesktopPlanes;
        DesktopPlanes &planes = *settled->desktop;
        planes.stage.retain(camera->stage);
        planes.rail.retain(camera->rail);
        retain_shelf_cards(*settled, base);
        if (camera->cover.surface.pixels)
        {
            planes.cover.retain(camera->cover);
        }
        const int *box = camera->outline;
        planes.outline_x = box[0];
        planes.outline_y = box[1];
        planes.origin_x = x;
        planes.origin_y = y;
        if (box[0] < box[2] && box[1] < box[3])
        {
            planes.outline.allocate(box[2] - box[0], box[3] - box[1]);
            if (replay(indicator, &planes.outline.surface, -box[0], -box[1], 0) != FVM_OK)
            {
                delete settled;
                return 0;
            }
        }
        settled->panes.reserve(base.panes.size());
        for (size_t i = 0; i < base.panes.size(); ++i)
        {
            const PaneTile &old = *base.panes[i];
            PaneTile *pane = new PaneTile;
            settled->panes.push_back(pane);
            pane->mark = old.mark;
            pane->mark.x += camera->shown_x;
            pane->mark.y += camera->shown_y;
            pane->mark.left += x - camera->origin_x;
            pane->mark.top += y - camera->origin_y;
            pane->hidden = old.hidden;
            pane->plane.retain(old.plane);
            if (old.base.surface.pixels)
            {
                pane->base.retain(old.base);
            }
        }
        settled->movable_panes = base.movable_panes;
        settled->floating_start = base.floating_start;
        return settled;
    }
    catch (const std::bad_alloc &)
    {
        delete settled;
        return 0;
    }
}

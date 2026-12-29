/* Copyright (c) 2026 bhgv
 * EN: Composite a detached transient clip over a complete desktop tile cache.
 * RU: Наложить независимый временный клип на полный кэш плиток desktop.
 */


/* EN: Restore rect from the frozen stage and composite intersecting layers in
 * painter order. Write only rect within the supplied surface.
 * RU: Восстановить rect из фона и наложить пересекающиеся слои в порядке
 * рисования. Записать только rect внутри переданного растра. */
static void patch_desktop_overlay(const FVM_MovieRaster &job, const int rect[4], FVM_RasterSurface *surface)
{
    const int left = rect[0];
    const int top = rect[1];
    const int right = rect[2];
    const int bottom = rect[3];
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
    compose_desktop_front(job, &region, left, top);
}


/* EN: Repaint a pane in the worker's job and surface. For retained patches,
 * update only the visible damage and preserve other pixels in the cached tile.
 * RU: Перерисовать панель в записи и растре рабочего потока. Для частичного
 * обновления ограничиться видимым участком и сохранить остальные пиксели плитки. */
static FVM_Result draw_desktop_overlay(FVM_MovieRaster &job, FVM_RasterSurface *surface,
    bool retained = false, const int *damage = NULL)
{
    PaneTile &tile = *job.panes[job.preview_tile - 1];
    const RasterMark &mark = tile.mark;
    tile.bitmap_reused = false;
    int left = retained ? std::max(0, -mark.x) : 0;
    int top = retained ? std::max(0, -mark.y) : 0;
    int right = retained ? std::min((int)mark.w, (int)surface->width - mark.x) : (int)mark.w;
    int bottom = retained ? std::min((int)mark.h, (int)surface->height - mark.y) : (int)mark.h;
    if (damage)
    {
        left = std::max(left, damage[0] - mark.x);
        top = std::max(top, damage[1] - mark.y);
        right = std::min(right, damage[2] - mark.x);
        bottom = std::min(bottom, damage[3] - mark.y);
    }
    if (left >= right || top >= bottom)
    {
        tile.plane.retain(job.preview_previous);
        return FVM_OK;
    }
    const bool clipped = left || top || right < (int)mark.w || bottom < (int)mark.h;
    if (!tile.base.surface.pixels && !clipped)
    {
        const FVM_Result result = draw_complete_pane(job, tile, 0, job.paints.size(), true);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else
    {
        tile.plane.allocate(mark.w, mark.h);
        if (clipped)
        {
            copy_desktop_base(job.preview_previous.surface, &tile.plane.surface);
        }
        FVM_RasterSurface target = tile.plane.surface;
        target.pixels += (size_t)top * target.stride + (size_t)left * 4;
        target.width = (unsigned)(right - left);
        target.height = (unsigned)(bottom - top);
        const FVM_RasterSurface &fixed = tile.base.surface;
        for (unsigned row = 0; row < target.height; ++row)
        {
            unsigned char *dst = target.pixels + row * target.stride;
            if (fixed.pixels)
            {
                std::memcpy(dst, fixed.pixels + (row + top) * fixed.stride + (size_t)left * 4,
                    (size_t)target.width * 4);
            }
            else
            {
                std::memset(dst, 0, (size_t)target.width * 4);
            }
        }
        for (size_t i = 0; i < job.paints.size(); ++i)
        {
            FVM_Result result = draw(*job.paints[i], &target, -mark.x - left, -mark.y - top);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    if (retained)
    {
        const int rect[4] = {mark.x + left, mark.y + top, mark.x + right, mark.y + bottom};
        patch_desktop_overlay(job, rect, surface);
    }
    else
    {
        copy_desktop_base(job.desktop->stage.surface, surface);
        compose_desktop_panes(job, 0, job.panes.size(), 0, surface);
        compose_desktop_front(job, surface, 0, 0);
    }
    return FVM_OK;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_raster_patch_reused_bitmap(const FVM_MovieRaster *job)
{
    return job && job->preview_tile && job->panes[job->preview_tile - 1]->bitmap_reused;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_patch_desktop_rect(FVM_MovieRaster *job, FVM_RasterSurface *surface,
    const int *damage)
{
    if (!job || !job->preview_tile || !surface || !surface->pixels || surface->width != job->width ||
        surface->height != job->height || surface->stride < (size_t)surface->width * 4 ||
        (damage && (damage[0] < 0 || damage[1] < 0 || damage[0] >= damage[2] || damage[1] >= damage[3] ||
            (unsigned)damage[2] > surface->width || (unsigned)damage[3] > surface->height)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        return draw_desktop_overlay(*job, surface, true, damage);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_patch_desktop(FVM_MovieRaster *job, FVM_RasterSurface *surface)
{
    return fvm_movie_raster_patch_desktop_rect(job, surface, NULL);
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
extern "C" int fvm_movie_raster_has_shelf(const FVM_MovieRaster *base)
{
    return base && base->desktop && base->shelf_cards;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_draw_shelf(FVM_MovieRaster *strip)
{
    const RasterMark *mark = strip ? shelf_strip(*strip, 0, strip->paints.size()) : 0;
    if (!mark || !matching_pane(*strip, *mark) || has_display_effects(*strip))
    {
        return FVM_INVALID_ARGUMENT;
    }
    // EN: Leave the shared text workers available to the editor.
    // RU: Оставить общие потоки растра текста редактору.
    strip->shelf_cards = raster_pane(*strip, *mark, false);
    return strip->shelf_cards ? FVM_OK : FVM_OUT_OF_MEMORY;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_raster_adopt_shelf(FVM_MovieRaster *base, FVM_MovieRaster *strip,
    FVM_RasterSurface *surface, int edges[4])
{
    if (!fvm_movie_raster_has_shelf(base) || !strip || !strip->shelf_cards || !surface || !surface->pixels ||
        surface->width != base->width ||
        surface->height != base->height || !matching_pane(*strip, base->shelf_cards->mark))
    {
        return 0;
    }
    const RasterMark &mark = strip->shelf_cards->mark;
    edges[0] = (std::max)(0, mark.x);
    edges[1] = (std::max)(0, mark.y);
    edges[2] = (std::min)((int)surface->width, mark.x + (int)mark.w);
    edges[3] = (std::min)((int)surface->height, mark.y + (int)mark.h);
    if (edges[0] >= edges[2] || edges[1] >= edges[3])
    {
        return 0;
    }
    std::swap(base->shelf_cards, strip->shelf_cards);
    patch_desktop_overlay(*base, edges, surface);
    return 1;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_raster_pane_damage(const FVM_MovieRaster *base, unsigned key, FVM_DesktopDamage *damage)
{
    if (!base || !base->desktop)
    {
        return 0;
    }
    const size_t count = base->panes.size();
    size_t index = damage->index;
    if (index >= count || (unsigned)base->panes[index]->mark.key != key)
    {
        index = count;
        for (size_t i = 0; i < count; ++i)
        {
            if ((unsigned)base->panes[i]->mark.key == key)
            {
                if (index != count)
                {
                    return 0;
                }
                index = i;
            }
        }
        if (index == count)
        {
            return 0;
        }
    }
    const PaneTile &tile = *base->panes[index];
    damage->index = index;
    damage->x = tile.mark.x;
    damage->y = tile.mark.y;
    damage->width = tile.hidden ? 0 : tile.mark.w;
    damage->height = tile.hidden ? 0 : tile.mark.h;
    return 1;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_raster_overlay_at(FVM_MovieRaster *overlay, const FVM_MovieRaster *base,
    const FVM_DesktopDamage *damage, int replace)
{
    if (!overlay || !base || !base->desktop || overlay->width != base->width || overlay->height != base->height)
    {
        return 0;
    }
    const size_t count = base->panes.size();
    const size_t selected = damage->index;
    if (selected >= count || base->panes[selected]->hidden ||
        (replace ? !matching_pane(*overlay, base->panes[selected]->mark) : !overlay->marks.empty()))
    {
        return 0;
    }
    try
    {
        overlay->panes.reserve(count);
        fvm_movie_raster_pane_cache(overlay, base->pane_cache);
        overlay->desktop = new DesktopPlanes;
        overlay->desktop->stage.retain(base->desktop->stage);
        retain_desktop_front(*overlay->desktop, *base->desktop);
        retain_shelf_cards(*overlay, *base);
        // EN: A table patch keeps the fixed list and its capture stamp.
        // RU: Обновление окна сохраняет неподвижный список и его ревизию.
        if (base->project_rows)
        {
            overlay->project_rows = new PaneTile;
            overlay->project_rows->mark = base->project_rows->mark;
            overlay->project_rows->hidden = false;
            overlay->project_rows->plane.retain(base->project_rows->plane);
        }
        for (size_t i = 0; i < count; ++i)
        {
            const PaneTile &prior = *base->panes[i];
            PaneTile *tile = new PaneTile;
            tile->mark = prior.mark;
            tile->hidden = prior.hidden;
            if (i == selected)
            {
                overlay->preview_previous.retain(prior.plane);
                if (replace)
                {
                    tile->mark.stamp.retain_pixels = overlay->marks[0].stamp.retain_pixels;
                }
                else
                {
                    const RasterPlane &fixed = prior.base.surface.pixels ? prior.base : prior.plane;
                    tile->base.retain(fixed);
                }
            }
            else
            {
                tile->plane.retain(prior.plane);
                tile->stroke = prior.stroke;
                if (prior.base.surface.pixels)
                {
                    tile->base.retain(prior.base);
                }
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


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_raster_overlay_backdrop(FVM_MovieRaster *overlay, const FVM_MovieRaster *base,
    unsigned key, int replace)
{
    FVM_DesktopDamage damage;
    damage.index = (size_t)-1;
    return fvm_movie_raster_pane_damage(base, key, &damage) &&
        fvm_movie_raster_overlay_at(overlay, base, &damage, replace);
}

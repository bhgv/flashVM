/* Copyright (c) 2026 bhgv
 * EN: Frozen drag planes prepared from detached painter ranges.
 * RU: Слои перетаскивания из независимых диапазонов команд рисования.
 */


namespace
{
const int drag_shift_limit = 4096; /* Maximum pointer displacement in either screen axis. */


/* EN: Locate one pane in the reusable table. Return the length if missing.
 * RU: Найти панель в переиспользуемом столе. Вернуть длину при отсутствии. */
size_t drag_tile_index(const FVM_MovieRaster &job, unsigned key)
{
    size_t i = 0;
    while (i < job.panes.size() && (unsigned)job.panes[i]->mark.key != key)
    {
        ++i;
    }
    return i;
}


/* EN: Find the unique draggable pane and its band's end for tile or command playback.
 * RU: Найти перемещаемую панель и конец её слоя в плитках либо командах. */
const RasterMark *find_drag(const FVM_MovieRaster *job, unsigned key, size_t &end)
{
    const RasterMark *pane = 0, *table = 0, *floating = 0;
    if (!job || !key || key > FVM_DESKTOP_RASTER_MAX_KEY)
    {
        return 0;
    }
    if (job->desktop)
    {
        const size_t i = drag_tile_index(*job, key);
        if (i >= job->movable_panes || job->panes[i]->hidden)
        {
            return 0;
        }
        for (size_t other = i + 1; other < job->panes.size(); ++other)
        {
            if ((unsigned)job->panes[other]->mark.key == key)
            {
                return 0;
            }
        }
        end = i < job->floating_start ? job->floating_start : job->movable_panes;
        return &job->panes[i]->mark;
    }
    size_t fixed_first = job->paints.size();
    for (size_t i = 0; i < job->marks.size(); ++i)
    {
        const RasterMark &mark = job->marks[i];
        if (mark.key == FVM_DESKTOP_RASTER_FIXED && fixed_first == job->paints.size())
        {
            fixed_first = mark.first;
        }
        if (mark.key == FVM_DESKTOP_RASTER_WINDOWS)
        {
            if (table)
            {
                return 0;
            }
            table = &mark;
        }
        if (mark.key == FVM_DESKTOP_RASTER_FLOATING && !floating)
        {
            floating = &mark;
        }
        if (mark.key == (int)key)
        {
            if (pane)
            {
                return 0;
            }
            pane = &mark;
        }
    }
    if (!pane || !table || !pane->w || !pane->h || pane->first >= pane->end ||
        pane->first < table->first || pane->end > table->end || pane->end > fixed_first ||
        ((size_t)job->width * job->height * 2 + (size_t)pane->w * pane->h) * 4 > max_recording_bytes)
    {
        return 0;
    }
    end = (std::min)(table->end, fixed_first);
    if (floating && pane->first < floating->first)
    {
        end = (std::min)(end, floating->first);
    }
    return pane;
}


}


struct FVM_MovieDrag
{
    RasterPlane back;  /* Composited stage and table siblings. */
    RasterPlane pane;  /* Owned pane if the recording has no complete tile cache. */
    RasterPlane front; /* Owned overlays when the recording cannot supply them. */
    const FVM_RasterSurface *contents; /* Pane pixels borrowed from the recording or owned above. */
    const FVM_RasterSurface *overlay;  /* Foreground pixels borrowed from the recording or owned above. */
    int x;          /* Tile left in the original displayed scene. */
    int y;          /* Tile top in the original displayed scene. */
};


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_raster_can_drag(const FVM_MovieRaster *job, unsigned key, double x, double y,
    double right_inset, int whole_pane)
{
    size_t end;
    const RasterMark *pane = find_drag(job, key, end);
    if (!pane)
    {
        return 0;
    }
    const double width = pane->width - (whole_pane ? 0 : right_inset * pane->scale);
    const double height = whole_pane ? pane->height : pane->header;
    return x >= pane->left && x < pane->left + width && y >= pane->top && y < pane->top + height;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_drag_preview_translation(const FVM_MovieRaster *job, unsigned key,
    double dx, double dy, int *x, int *y)
{
    if (!(dx >= -drag_shift_limit && dx <= drag_shift_limit &&
        dy >= -drag_shift_limit && dy <= drag_shift_limit))
    {
        return 0;
    }
    size_t end;
    const RasterMark *pane = find_drag(job, key, end);
    if (!pane)
    {
        return 0;
    }
    *x = (int)(std::floor(pane->left + dx) - std::floor(pane->left));
    *y = (int)(std::floor(pane->top + dy) - std::floor(pane->top));
    return 1;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" int fvm_movie_drag_translation(const FVM_MovieRaster *job, unsigned key, double dx, double dy,
    int *x, int *y)
{
    return job && job->desktop && fvm_movie_drag_preview_translation(job, key, dx, dy, x, y);
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" void fvm_movie_drag_place(FVM_MovieRaster *job, unsigned key, double dx, double dy,
    int x, int y, int hidden, FVM_MovieDrag *layers)
{
    const size_t at = drag_tile_index(*job, key);
    const size_t end = at < job->floating_start ? job->floating_start : job->movable_panes;
    PaneTile *tile = job->panes[at];
    tile->hidden = hidden != 0;
    tile->mark.left += dx;
    tile->mark.top += dy;
    tile->mark.x += x;
    tile->mark.y += y;
    if (layers)
    {
        layers->x = tile->mark.x;
        layers->y = tile->mark.y;
    }
    for (size_t i = at + 1; i < end; ++i)
    {
        job->panes[i - 1] = job->panes[i];
    }
    job->panes[end - 1] = tile;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_drag_prepare(const FVM_MovieRaster *job, unsigned key, FVM_MovieDrag **out)
{
    size_t table_end;
    const RasterMark *pane = find_drag(job, key, table_end);
    if (!pane || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_MovieDrag *layers = new (std::nothrow) FVM_MovieDrag;
    if (!layers)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result = FVM_OK;
    try
    {
        layers->x = pane->x;
        layers->y = pane->y;
        layers->back.allocate(job->width, job->height);
        if (job->desktop)
        {
            copy_desktop_base(job->desktop->stage.surface, &layers->back.surface);
            compose_desktop_panes(*job, 0, table_end, key, &layers->back.surface);
            layers->contents = &job->panes[drag_tile_index(*job, key)]->plane.surface;
            layers->overlay = &job->desktop->front.surface;
            if (table_end < job->panes.size() || !job->desktop->front.surface.pixels)
            {
                layers->front.allocate(job->width, job->height);
                compose_desktop_panes(*job, table_end, job->panes.size(), 0, &layers->front.surface);
                compose_desktop_front(*job->desktop, &layers->front.surface, 0, 0);
                layers->overlay = &layers->front.surface;
            }
            *out = layers;
            return FVM_OK;
        }
        layers->pane.allocate(pane->w, pane->h);
        layers->front.allocate(job->width, job->height);
        layers->contents = &layers->pane.surface;
        layers->overlay = &layers->front.surface;
        clear(&layers->back.surface, job->background);
        size_t cached = 0;
        for (size_t i = 0; i < job->paints.size() && result == FVM_OK; ++i)
        {
            if (cached < job->panes.size() && job->panes[cached]->mark.first == i)
            {
                const PaneTile &tile = *job->panes[cached++];
                if (tile.mark.key == pane->key)
                {
                    fvm_raster_over(&layers->pane.surface, &tile.plane.surface, 0, 0);
                }
                else
                {
                    FVM_RasterSurface *target = i < table_end ? &layers->back.surface : &layers->front.surface;
                    fvm_raster_over(target, &tile.plane.surface, tile.mark.x, tile.mark.y);
                }
                i = tile.mark.end - 1;
            }
            else if (i >= pane->first && i < pane->end)
            {
                result = draw(*job->paints[i], &layers->pane.surface, -pane->x, -pane->y);
            }
            else
            {
                FVM_RasterSurface *target = i < table_end ? &layers->back.surface : &layers->front.surface;
                result = draw(*job->paints[i], target);
            }
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result != FVM_OK)
    {
        delete layers;
        return result;
    }
    *out = layers;
    return FVM_OK;
}


namespace
{
/* EN: Compute the pane rectangle in its frozen coordinate system.
 * RU: Вычислить прямоугольник панели в координатах замороженных слоёв. */
void drag_rectangle(const FVM_MovieDrag &layers, const FVM_DesktopDragPose &pose, int edges[4])
{
    edges[0] = layers.x + (pose.resize ? 0 : pose.dx);
    edges[1] = layers.y + (pose.resize ? 0 : pose.dy);
    const int width = (int)layers.contents->width + (pose.resize ? pose.dx : 0);
    const int height = (int)layers.contents->height + (pose.resize ? pose.dy : 0);
    edges[2] = edges[0] + (std::max)(0, width);
    edges[3] = edges[1] + (std::max)(0, height);
}


/* EN: Check both preview coordinates and the target before using integer tile arithmetic.
 * RU: Проверить координаты предпросмотра и целевой растр до вычисления границ. */
bool valid_drag_target(const FVM_MovieDrag *layers, const FVM_DesktopDragPose *pose, const FVM_RasterSurface *dst)
{
    return layers && pose && dst && dst->pixels &&
        pose->dx >= -drag_shift_limit && pose->dx <= drag_shift_limit &&
        pose->dy >= -drag_shift_limit && pose->dy <= drag_shift_limit &&
        dst->width == layers->back.surface.width && dst->height == layers->back.surface.height &&
        dst->stride >= (size_t)dst->width * 4;
}


/* EN: Composite a cropped preview using the same sample origin as full drawing.
 * RU: Собрать участок предпросмотра, сохраняя начало отсчёта полного растра. */
void composite_drag(const FVM_MovieDrag &layers, const FVM_DesktopDragPose &pose,
    FVM_RasterSurface *dst, const int edges[4])
{
    const int left = edges[0], top = edges[1];
    if (left >= edges[2] || top >= edges[3])
    {
        return;
    }
    FVM_RasterSurface region = *dst;
    region.pixels += (size_t)top * dst->stride + (size_t)left * 4;
    region.width = (unsigned)(edges[2] - left);
    region.height = (unsigned)(edges[3] - top);
    const FVM_RasterSurface &back = layers.back.surface;
    for (unsigned row = 0; row < region.height; ++row)
    {
        std::memcpy(region.pixels + row * region.stride,
            back.pixels + (row + (unsigned)top) * back.stride + (size_t)left * 4, (size_t)region.width * 4);
    }
    if (pose.resize && (pose.dx || pose.dy))
    {
        fvm_raster_over_scaled(&region, layers.contents, layers.x - left, layers.y - top,
            (int)layers.contents->width + pose.dx, (int)layers.contents->height + pose.dy);
    }
    else if (!pose.hidden)
    {
        fvm_raster_over(&region, layers.contents, layers.x + pose.dx - left, layers.y + pose.dy - top);
    }
    fvm_raster_over(&region, layers.overlay, -left, -top);
}
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_drag_draw(const FVM_MovieDrag *layers, int dx, int dy, int hidden,
    int resize, FVM_RasterSurface *dst)
{
    const FVM_DesktopDragPose pose = {dx, dy, hidden, resize};
    if (!valid_drag_target(layers, &pose, dst))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const int edges[4] = {0, 0, (int)dst->width, (int)dst->height};
    composite_drag(*layers, pose, dst, edges);
    return FVM_OK;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_drag_draw_damage(const FVM_MovieDrag *layers,
    const FVM_DesktopDragPose *previous, const FVM_DesktopDragPose *next, FVM_RasterSurface *dst, int edges[4])
{
    if (!edges || !valid_drag_target(layers, previous, dst) || !valid_drag_target(layers, next, dst))
    {
        return FVM_INVALID_ARGUMENT;
    }
    int old_rect[4], new_rect[4];
    drag_rectangle(*layers, *previous, old_rect);
    drag_rectangle(*layers, *next, new_rect);
    if (previous->hidden && !previous->resize)
    {
        std::memcpy(old_rect, new_rect, sizeof(old_rect));
    }
    if (next->hidden && !next->resize)
    {
        std::memcpy(new_rect, old_rect, sizeof(new_rect));
    }
    if (previous->hidden && !previous->resize && next->hidden && !next->resize)
    {
        std::memset(edges, 0, 4 * sizeof(*edges));
        return FVM_OK;
    }
    edges[0] = (std::min)((int)dst->width, (std::max)(0, (std::min)(old_rect[0], new_rect[0])));
    edges[1] = (std::min)((int)dst->height, (std::max)(0, (std::min)(old_rect[1], new_rect[1])));
    edges[2] = (std::max)(edges[0], (std::min)((int)dst->width, (std::max)(old_rect[2], new_rect[2])));
    edges[3] = (std::max)(edges[1], (std::min)((int)dst->height, (std::max)(old_rect[3], new_rect[3])));
    composite_drag(*layers, *next, dst, edges);
    return FVM_OK;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" void fvm_movie_drag_destroy(FVM_MovieDrag *layers)
{
    delete layers;
}

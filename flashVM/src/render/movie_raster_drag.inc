/* Copyright (c) 2026 bhgv
 * EN: Frozen drag planes prepared from detached painter ranges.
 * RU: Слои перетаскивания из независимых диапазонов команд рисования.
 */


namespace
{
/* EN: Find the unique marked pane and ensure it is inside the table range.
 * RU: Найти единственную панель и проверить её принадлежность диапазону стола. */
const RasterMark *find_drag(const FVM_MovieRaster *job, unsigned key, size_t &end)
{
    const RasterMark *pane = 0, *table = 0;
    if (!job || !key || key > 65535)
    {
        return 0;
    }
    for (size_t i = 0; i < job->marks.size(); ++i)
    {
        const RasterMark &mark = job->marks[i];
        if (mark.key == -1)
        {
            if (table)
            {
                return 0;
            }
            table = &mark;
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
        pane->first < table->first || pane->end > table->end ||
        ((size_t)job->width * job->height * 2 + (size_t)pane->w * pane->h) * 4 > max_recording_bytes)
    {
        return 0;
    }
    end = table->end;
    return pane;
}


}


struct FVM_MovieDrag
{
    RasterPlane back;  /* Stage and table siblings. */
    RasterPlane pane;  /* Transparent tile with the entire window. */
    RasterPlane front; /* Shelf, tools and any overlay above the table. */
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
        layers->pane.allocate(pane->w, pane->h);
        layers->front.allocate(job->width, job->height);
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
                    fvm_raster_over(&layers->back.surface, &tile.plane.surface, tile.mark.x, tile.mark.y);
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


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_drag_draw(const FVM_MovieDrag *layers, int dx, int dy, int hidden, FVM_RasterSurface *dst)
{
    if (!layers || !dst || !dst->pixels || dx < -4096 || dx > 4096 || dy < -4096 || dy > 4096 ||
        dst->width != layers->back.surface.width || dst->height != layers->back.surface.height ||
        dst->stride < (size_t)dst->width * 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_RasterSurface &base = layers->back.surface;
    for (unsigned row = 0; row < dst->height; ++row)
    {
        std::memcpy(dst->pixels + row * dst->stride, base.pixels + row * base.stride, base.stride);
    }
    if (!hidden)
    {
        fvm_raster_over(dst, &layers->pane.surface, layers->x + dx, layers->y + dy);
    }
    fvm_raster_over(dst, &layers->front.surface, 0, 0);
    return FVM_OK;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" void fvm_movie_drag_destroy(FVM_MovieDrag *layers)
{
    delete layers;
}

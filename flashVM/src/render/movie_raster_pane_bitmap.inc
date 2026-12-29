/* Copyright (c) 2026 bhgv
 * EN: Retain complete immutable pane bitmaps using exact detached paint inputs.
 * RU: Удерживать полные неизменяемые плитки панелей по точным параметрам отрисовки.
 */


/* EN: Build a key for a complete transparent pane, in the tile's local pixel grid.
 * RU: Собрать ключ полной прозрачной панели в локальной сетке пикселей плитки. */
static bool pane_bitmap_key(const FVM_MovieRaster &job, const RasterMark &mark, size_t first, size_t end,
    fvm_detail::vector<unsigned char> &bytes)
{
    if (!mark.stamp.retain_pixels || !fvm_raster_cache_fits(job.pane_cache, mark.w, mark.h))
    {
        return false;
    }
    try
    {
        PaintKey key(bytes);
        /* EN: A layer begins with its positive width. A prefix begins with zero
         * followed by its positive width. A complete pane begins with two zeros.
         * RU: Ключ слоя начинается с положительной ширины. У префикса сначала
         * ноль, затем положительная ширина. У полной панели в начале два нуля. */
        const unsigned int tag[2] = {0, 0};
        key.append(tag, sizeof(tag));
        key.scalar(mark.w);
        key.scalar(mark.h);
        key.scalar(mark.x);
        key.scalar(mark.y);
        key.scalar(job.width);
        key.scalar(job.height);
        return key_replay_range(key, job, first, end, -mark.x, -mark.y);
    }
    catch (const std::bad_alloc &)
    {
        return false;
    }
}


/* EN: Retain an exact cached tile or render the complete isolated pane on the worker.
 * A miss only replays the pane's range. Publish pixels after all its paints succeed.
 * RU: Удержать точную плитку либо нарисовать отдельную панель целиком в рабочем потоке.
 * При промахе воспроизвести только её команды. Сохранить пиксели после успешной отрисовки. */
static FVM_Result draw_complete_pane(const FVM_MovieRaster &job, PaneTile &tile,
    size_t first, size_t end, bool parallel_text)
{
    const RasterMark &mark = tile.mark;
    fvm_detail::vector<unsigned char> key;
    const bool retain = pane_bitmap_key(job, mark, first, end, key);
    if (retain && fvm_raster_cache_find(job.pane_cache, key, tile.plane))
    {
        tile.bitmap_reused = true;
        return FVM_OK;
    }
    tile.plane.allocate(mark.w, mark.h);
    const size_t start = seed_pane_prefix(job, first, end, tile.plane.surface, -mark.x, -mark.y);
    for (size_t i = start; i < end; ++i)
    {
        const FVM_Result result = draw(*job.paints[i], &tile.plane.surface, -mark.x, -mark.y, 0, false, 0, parallel_text);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (retain)
    {
        fvm_raster_cache_store(job.pane_cache, key, tile.plane);
    }
    return FVM_OK;
}

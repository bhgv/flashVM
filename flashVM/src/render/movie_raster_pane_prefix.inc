/* Copyright (c) 2026 bhgv
 * EN: Reuse the initial solid paints of a pane over a transparent destination.
 * RU: Переиспользование первых однотонных команд панели поверх прозрачного слоя.
 */

#define FVM_PANE_PREFIX_KEY_TAG 0U /* Group keys start with positive width. / Ширина группы положительна. */


/* EN: Save the exact leading paints, their integer offset and output dimensions.
 * Return false if the existing bitmap cache cannot admit the key or tile.
 * RU: Сохранить начальные команды, их целый сдвиг и размеры вывода.
 * Вернуть false, если кэш битмапов не принимает ключ или плитку.
 */
static bool pane_prefix_key(const FVM_MovieRaster &job, size_t first, size_t end,
    const FVM_RasterSurface &target, int x, int y, fvm_detail::vector<unsigned char> &bytes)
{
    if (!target.width || !target.height || target.height > FVM_BITMAP_CACHE_PIXEL_BYTES / 4U / target.width)
    {
        return false;
    }
    PaintKey key(bytes);
    key.scalar(FVM_PANE_PREFIX_KEY_TAG);
    key.scalar(target.width);
    key.scalar(target.height);
    key.scalar(x);
    key.scalar(y);
    key.scalar(end - first);
    for (size_t i = first; i < end; ++i)
    {
        if (!key_paint(key, *job.paints[i], 0, 0))
        {
            return false;
        }
    }
    return key.complete();
}


/* EN: Seed a zeroed target with the leading solid paints from [first, end).
 * Return the first paint to replay. A miss or failure leaves the target zeroed
 * until an independent scratch plane has been rendered completely.
 * RU: Заполнить обнулённую цель начальными однотонными командами из [first, end).
 * Вернуть индекс первой оставшейся команды. При промахе или ошибке цель
 * остаётся обнулённой до завершения отрисовки отдельного рабочего слоя.
 */
static size_t seed_pane_prefix(const FVM_MovieRaster &job, size_t first, size_t end,
    FVM_RasterSurface &target, int x, int y)
{
    if (!job.pane_cache)
    {
        return first;
    }
    size_t next = first;
    while (next < end && job.paints[next]->kind == Solid)
    {
        ++next;
    }
    try
    {
        fvm_detail::vector<unsigned char> key;
        if (next == first || !pane_prefix_key(job, first, next, target, x, y, key))
        {
            return first;
        }
        RasterPlane pixels;
        if (!fvm_raster_cache_find(job.pane_cache, key, pixels))
        {
            pixels.allocate(target.width, target.height);
            for (size_t i = first; i < next; ++i)
            {
                if (draw(*job.paints[i], &pixels.surface, x, y) != FVM_OK)
                {
                    return first;
                }
            }
            fvm_raster_cache_store(job.pane_cache, key, pixels);
        }
        /* EN: Copy bytes so later source-over paints use the original rounding.
         * RU: Копировать байты, сохраняя исходное округление при дальнейших наложениях. */
        copy_desktop_base(pixels.surface, &target);
        return next;
    }
    catch (const std::bad_alloc &)
    {
        return first;
    }
}

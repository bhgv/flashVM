/* Copyright (c) 2026 bhgv
 * EN: Keep finished opaque widget crops without visiting their display children.
 * RU: Удерживать готовые области непрозрачных виджетов без обхода потомков.
 */
namespace
{


/* EN: Prepare an exact key within the existing context bitmap budget.
 * RU: Построить точный ключ в пределах существующего бюджета битмапов. */
bool init_crop(RetainedCrop &crop, FVM_RasterCache *cache, const FVM_MovieRaster &job, const FVM_OpaqueCropStamp &stamp)
{
    const FVM_PathBounds &box = stamp.box;
    if (!cache || !stamp.identity || !stamp.revision ||
        !(box.x_min >= 0 && box.y_min >= 0 && box.x_max <= job.width && box.y_max <= job.height) ||
        box.x_min != std::floor(box.x_min) || box.y_min != std::floor(box.y_min) ||
        box.x_max != std::floor(box.x_max) || box.y_max != std::floor(box.y_max) ||
        !(box.x_max > box.x_min && box.y_max > box.y_min))
    {
        return false;
    }
    crop.x = (int)box.x_min;
    crop.y = (int)box.y_min;
    crop.width = (unsigned)(box.x_max - box.x_min);
    crop.height = (unsigned)(box.y_max - box.y_min);
    if (!fvm_raster_cache_fits(cache, crop.width, crop.height))
    {
        return false;
    }
    PaintKey key(crop.key);
    const unsigned tag[] = {0, 0, 0};
    key.append(tag, sizeof(tag));
    key.scalar(stamp.identity);
    key.scalar(stamp.revision);
    key.scalar(stamp.quality);
    key.scalar(stamp.scale_x);
    key.scalar(stamp.scale_y);
    key.scalar(crop.x);
    key.scalar(crop.y);
    key.scalar(crop.width);
    key.scalar(crop.height);
    fvm_raster_cache_retain(cache);
    crop.cache = cache;
    return key.complete();
}


/* EN: Check the entire tile before using it independently of the backdrop.
 * RU: Проверить всю плитку перед показом независимо от подложки. */
bool opaque_pixels(const FVM_RasterSurface &surface)
{
    for (unsigned y = 0; y < surface.height; ++y)
    {
        const unsigned char *line = surface.pixels + y * surface.stride + 3;
        for (unsigned x = 0; x < surface.width; ++x)
        {
            if (line[x * 4U] != 255)
            {
                return false;
            }
        }
    }
    return true;
}
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
bool fvm_movie_raster_retain_crop(FVM_MovieRaster *job, FVM_RasterCache *cache, const FVM_OpaqueCropStamp &stamp)
{
    if (!job || job->record_clip_spans || job->silhouette ||
        sizeof(Paint) + sizeof(RetainedCrop) + sizeof(RasterPlane) > fvm_movie_raster_available(job))
    {
        return false;
    }
    Paint *paint = new (std::nothrow) Paint;
    if (!paint)
    {
        return false;
    }
    try
    {
        paint->opaque_crop = new RetainedCrop;
        RetainedCrop &crop = *paint->opaque_crop;
        paint->frozen = new RasterPlane;
        if (init_crop(crop, cache, *job, stamp) &&
            sizeof(Paint) + sizeof(RetainedCrop) + sizeof(RasterPlane) + crop.key.size() <= fvm_movie_raster_available(job) &&
            fvm_raster_cache_find(cache, crop.key, *paint->frozen))
        {
            paint->kind = FrozenPane;
            paint->frozen_x = crop.x;
            paint->frozen_y = crop.y;
            job->paints.push_back(paint);
            *job->budget_used += sizeof(Paint) + sizeof(RetainedCrop) + sizeof(RasterPlane) + crop.key.size();
            ++*job->crop_count;
            return true;
        }
    }
    catch (const std::bad_alloc &)
    {
        /* EN: Ordinary recording remains available. / RU: Обычная запись остаётся доступной. */
    }
    delete paint;
    return false;
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
void fvm_movie_raster_cache_crop(FVM_MovieRaster *job, size_t first, FVM_RasterCache *cache,
    const FVM_OpaqueCropStamp &stamp)
{
    if (!job || job->record_clip_spans || job->silhouette || first >= job->paints.size() ||
        job->paints.size() - first != 1 || sizeof(RetainedCrop) > fvm_movie_raster_available(job))
    {
        return;
    }
    Paint &paint = *job->paints[first];
    if (paint.opaque_crop || !paint.group || !paint.group->cropped)
    {
        return;
    }
    const FVM_PathBounds &box = paint.group->crop;
    if (box.x_min != stamp.box.x_min || box.y_min != stamp.box.y_min ||
        box.x_max != stamp.box.x_max || box.y_max != stamp.box.y_max ||
        !local_pane_paints(*job, first, job->paints.size()))
    {
        return;
    }
    RetainedCrop *crop = 0;
    try
    {
        crop = new RetainedCrop;
        if (init_crop(*crop, cache, *job, stamp) && sizeof(RetainedCrop) + crop->key.size() <= fvm_movie_raster_available(job))
        {
            paint.opaque_crop = crop;
            *job->budget_used += sizeof(RetainedCrop) + crop->key.size();
            return;
        }
    }
    catch (const std::bad_alloc &)
    {
        /* EN: The original clipped paints remain intact. / RU: Исходные команды отсечения сохранены. */
    }
    delete crop;
}


/* EN: Record the number of capture-time skips without walking any frozen children.
 * RU: Посчитать пропуски при записи, не обходя замороженных потомков. */
extern "C" size_t fvm_movie_raster_reused_crops(const FVM_MovieRaster *job)
{
    return job ? *job->crop_count : 0;
}


/* EN: Blit only the intersection of the verified opaque plane and the target.
 * RU: Скопировать только пересечение проверенного непрозрачного растра и цели. */
static void copy_opaque_crop(FVM_RasterSurface &target, const FVM_RasterSurface &source, int x, int y)
{
    const int left = std::max(0, x), top = std::max(0, y);
    const int right = std::min((int)target.width, x + (int)source.width);
    const int bottom = std::min((int)target.height, y + (int)source.height);
    if (right <= left || bottom <= top)
    {
        return;
    }
    const size_t bytes = (size_t)(right - left) * 4U;
    for (int row = top; row < bottom; ++row)
    {
        std::memcpy(target.pixels + row * target.stride + left * 4U,
            source.pixels + (row - y) * source.stride + (left - x) * 4U, bytes);
    }
}


/* EN: Replay an opaque crop or prepare it on the raster worker once.
 * RU: Вывести непрозрачную область либо один раз подготовить её в растровом потоке. */
static bool draw_retained_crop(const Paint &paint, FVM_RasterSurface *target, int x, int y, size_t *available,
    bool in_layer, FVM_RasterShaderPoll *poll)
{
    const RetainedCrop &crop = *paint.opaque_crop;
    RasterPlane tile;
    try
    {
        if (!fvm_raster_cache_find(crop.cache, crop.key, tile))
        {
            const size_t bytes = (size_t)crop.width * crop.height * 4U;
            size_t budget = available ? *available : max_layer_scratch_bytes;
            if (bytes > budget)
            {
                return false;
            }
            budget -= bytes;
            tile.allocate(crop.width, crop.height);
            if (draw_group(*paint.group, &tile.surface, -crop.x, -crop.y, &budget, in_layer, poll) != FVM_OK ||
                !opaque_pixels(tile.surface))
            {
                return false;
            }
            fvm_detail::vector<unsigned char> key(crop.key);
            fvm_raster_cache_store(crop.cache, key, tile);
        }
        copy_opaque_crop(*target, tile.surface, crop.x + x, crop.y + y);
        return true;
    }
    catch (const std::bad_alloc &)
    {
        return false;
    }
}

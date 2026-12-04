/* Copyright (c) 2026 bhgv
 * EN: Record the coverage of a scripted mask and isolate its target's paint.
 * RU: Запись покрытия маски из скрипта и изолированная отрисовка её цели.
 */


/* [GC:] EN: Composite clip through its current mask in the caller's viewport.
 * drawing_base substitutes clip-local coordinates for bitmap drawing. When
 * present, projected is the resulting clip-to-surface matrix. Caller holds the
 * scene barrier. handled is false if there is no attached mask.
 * RU: Нарисовать clip через маску в текущей проекции. drawing_base заменяет
 * локальные координаты при рисовании в растр, тогда projected ведёт из clip
 * на поверхность. Вызывающий удерживает барьер сцены. handled сообщает о маске. */
FVM_Result render_script_mask(FVM_Context *context, FVM_Object *clip, FVM_RasterSurface *surface,
    const ColorAffine &color, unsigned depth, const FVM_Affine *drawing_base, const FVM_Affine *viewport,
    const FVM_Affine &projected, FVM_RasterSurface *coverage, FVM_MoviePathSink sink, FVM_MovieRaster *recording,
    bool &handled)
{
    FVM_Object *mask = 0;
    FVM_Result result = fvm_movieclip_mask_link(context, clip, false, mask);
    handled = mask != 0;
    if (result != FVM_OK || !mask)
    {
        return result;
    }
    if (coverage || sink)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *target_state = 0, *mask_state = 0;
    unsigned version = 0;
    result = state(clip, target_state);
    if (result == FVM_OK)
    {
        result = state(mask, mask_state);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_movie_version(context, clip, &version);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const bool alpha = (!version || version >= FVM_SWF_VERSION_8) && fvm_clip_uses_bitmap_cache(mask_state);
    if (alpha && !fvm_clip_uses_bitmap_cache(target_state))
    {
        return FVM_OK;
    }
    FVM_Affine projection = viewport ? *viewport : identity();
    if (drawing_base)
    {
        FVM_Affine world;
        result = matrix(context, clip, world);
        if (result != FVM_OK || !invert(world))
        {
            return result;
        }
        projection = multiply(projected, world);
    }
    MaskRecording temporary;
    if (!recording)
    {
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        temporary.job = fvm_movie_raster_create(surface->width, surface->height, transparent);
        if (!temporary.job)
        {
            return FVM_OUT_OF_MEMORY;
        }
        recording = temporary.job;
    }
    FVM_MovieRaster *picture = 0, *group = 0;
    result = fvm_movie_raster_mask(recording, &picture, !alpha);
    if (result == FVM_OK)
    {
        const ColorAffine opaque;
        result = render(context, mask, surface, opaque, depth + 1, 0, 0, &projection, 0, 0, picture,
            false, true, !alpha);
    }
    if (result == FVM_OK)
    {
        result = fvm_movie_raster_masked(recording, &picture, 1, &group);
    }
    if (result == FVM_OK)
    {
        result = render(context, clip, surface, color, depth, drawing_base, 0, viewport, 0, 0, group, false, true);
    }
    return result == FVM_OK && temporary.job ? fvm_movie_raster_composite(temporary.job, surface) : result;
}

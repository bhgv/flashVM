/* Copyright (c) 2026 bhgv
 * EN: Record the coverage of a scripted mask and isolate its target's paint.
 * RU: Запись покрытия маски из скрипта и изолированная отрисовка её цели.
 */


/* [GC:] EN: Form the mask parent's affine drawing basis in context, stopping
 * at the retained source root. The root pose is excluded and its scroll origin
 * is retained. The immediate mask's visual local matrix is read by render,
 * not this function. out is published only on success; guest affine getters
 * may fail or change ancestry. Caller retains both objects under native barrier.
 * RU: Составить affine-базис родителя mask в context до удерживаемого корня
 * источника. Исключить позу корня и учесть его scroll origin. Локальную
 * матрицу самой маски читает render. Запись out только при успехе; геттеры
 * affine могут изменить дерево или завершиться ошибкой. Объекты удерживаются. */
FVM_Result mask_parent_basis(FVM_Context *context, FVM_Object *mask,
    const SpatialDrawingBasis &basis, FVM_Affine &out)
{
    FVM_Affine relative = identity();
    unsigned levels = 0;
    for (FVM_Object *node = parent(mask); node; node = parent(node))
    {
        if (node->owner != context || ++levels > FVM_MOVIECLIP_MATRIX_MAX_ANCESTORS)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (node == basis.root)
        {
            FVM_Object *data = 0;
            const FVM_Result result = state(node, data);
            if (result != FVM_OK)
            {
                return result;
            }
            FVM_Affine device = basis.device;
            double rect[4];
            if (fvm_movieclip_viewport::rectangle(*data, rect))
            {
                offset_viewport(device, rect[0], rect[1]);
            }
            out = multiply(device, relative);
            return FVM_OK;
        }
        FVM_Affine local;
        const FVM_Result result = visual_matrix(context, node, local);
        if (result != FVM_OK)
        {
            return result;
        }
        relative = multiply(local, relative);
    }
    return FVM_INVALID_ARGUMENT;
}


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
    bool &handled, const SpatialDrawingBasis *basis)
{
    FVM_Object *mask = 0;
    bool same_basis = false;
    FVM_Result result = fvm_movieclip_mask_link(context, clip, false, mask,
        basis ? basis->root : 0, &same_basis);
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
    FVM_Affine mask_base;
    if (same_basis)
    {
        result = mask_parent_basis(context, mask, *basis, mask_base);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else if (drawing_base)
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
        result = render(context, mask, surface, opaque, depth + 1,
            same_basis ? &mask_base : 0, 0, same_basis ? 0 : &projection, 0, 0, picture,
            false, true, !alpha, same_basis ? basis : 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_movie_raster_masked(recording, &picture, 1, &group);
    }
    if (result == FVM_OK)
    {
        result = render(context, clip, surface, color, depth, drawing_base, 0, viewport, 0, 0, group,
            false, true, false, basis);
    }
    return result == FVM_OK && temporary.job ? fvm_movieclip_composite_owner(context, temporary.job, surface) : result;
}

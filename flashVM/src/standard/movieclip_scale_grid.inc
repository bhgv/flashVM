/* Copyright (c) 2026 bhgv
 * EN: Connect Scale9 to the existing MovieClip bounds, projection and painter.
 * RU: Подключение Scale9 к габаритам, проекции и отрисовке MovieClip.
 */


using fvm_movieclip_scale_grid::scale_grid_rect;
using fvm_movieclip_scale_grid::scale_grid_get;
using fvm_movieclip_scale_grid::scale_grid_set;


/* [GC:] EN: Derive the natural bounds from the current graphics and the frame's children.
 * RU: Получить исходные габариты из текущей графики и дочерних фигур кадра. */
FVM_Result prepare_scale_grid(FVM_Context *context, FVM_Object *clip, FVM_Object *data,
    const FVM_Affine &projected, FVM_MovieScaleGrid &grid, bool &active)
{
    FVM_PathBounds center;
    bool present = false;
    active = false;
    FVM_Result result = scale_grid_rect(context, clip, data, center, present);
    if (result != FVM_OK || !present)
    {
        return result;
    }
    FVM_Affine own;
    result = local_matrix(context, clip, own);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_PathBounds natural;
    bool any = false;
    result = bounds(context, clip, identity(), true, natural, any, 0, true, false);
    if (result == FVM_OK && any)
    {
        active = fvm_movie_scale_grid(natural, center, own, projected, grid);
    }
    return result;
}


/* [GC:] EN: Paint one scaled clip as cropped slices while keeping its outer effects together.
 * RU: Нарисовать масштабированный клип по участкам с общей внешней группой эффектов. */
FVM_Result render_scale_grid(FVM_Context *context, FVM_Object *clip, FVM_Object *data, FVM_RasterSurface *surface,
    const ColorAffine &parent_color, unsigned depth, const FVM_Affine *drawing_base, FVM_RasterSurface *coverage,
    FVM_MoviePathSink sink, FVM_MovieRaster *recording, const FVM_Affine &world, const FVM_Affine &projected,
    const FVM_Affine *viewport, bool silhouette, bool &handled)
{
    handled = false;
    if (drawing_base && !depth)
    {
        return FVM_OK;
    }
    FVM_MovieScaleGrid grid;
    FVM_Result result = prepare_scale_grid(context, clip, data, projected, grid, handled);
    if (result != FVM_OK || !handled)
    {
        return result;
    }
    if (coverage || sink)
    {
        return FVM_UNSUPPORTED;
    }

    FVM_Affine inverse = world;
    if (!invert(inverse))
    {
        return FVM_OK;
    }
    MaskRecording temporary;
    if (!recording)
    {
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        temporary.job = fvm_movie_raster_create(surface->width, surface->height, transparent);
        recording = temporary.job;
        if (!recording)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    FVM_MovieEffectLayer effects;
    result = silhouette ? FVM_OK :
        effects.begin(data, surface, false, recording, viewport, context->drag_clip == clip && !drawing_base);
    for (unsigned row = 0; result == FVM_OK && row + 1 < FVM_SCALE_GRID_LINES; ++row)
    {
        for (unsigned column = 0; result == FVM_OK && column + 1 < FVM_SCALE_GRID_LINES; ++column)
        {
            FVM_MovieRaster *slice = 0;
            FVM_Affine projection;
            result = fvm_movie_scale_slice(recording, grid, column, row, projection, &slice);
            if (result == FVM_OK && slice)
            {
                const FVM_Affine correction = multiply(projection, inverse);
                if (drawing_base)
                {
                    const FVM_Affine base = multiply(correction, *drawing_base);
                    result = render(context, clip, surface, parent_color, depth, &base, 0, 0, 0, 0, slice, true,
                        true, silhouette);
                }
                else
                {
                    result = render(context, clip, surface, parent_color, depth, 0, 0, &correction, 0, 0, slice,
                        true, true, silhouette);
                }
            }
        }
    }
    if (result == FVM_OK)
    {
        result = effects.finish(context, surface);
    }
    return result == FVM_OK && temporary.job ? fvm_movieclip_composite_owner(context, temporary.job, surface) : result;
}

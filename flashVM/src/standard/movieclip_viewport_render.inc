/* Copyright (c) 2026 bhgv
 * EN: Record viewport clipping and an optional opaque backing in the existing raster compositor.
 * RU: Записать область отсечения и непрозрачный фон в существующую растровую композицию.
 */


/* EN: Add a clip-local rectangle using the same projected matrix as its content.
 * RU: Добавить локальный прямоугольник с тем же преобразованием, что у содержимого. */
FVM_Result viewport_path(const FVM_PathBounds &box, const FVM_Affine &matrix, FVM_Path *path)
{
    const double x[] = {box.x_min, box.x_max, box.x_max, box.x_min};
    const double y[] = {box.y_min, box.y_min, box.y_max, box.y_max};
    FVM_Result result = FVM_OK;
    for (unsigned int i = 0; result == FVM_OK && i <= sizeof(x) / sizeof(*x); ++i)
    {
        FVM_PathCommand command = {};
        if (i == sizeof(x) / sizeof(*x))
        {
            command.verb = FVM_PATH_CLOSE;
        }
        else
        {
            command.verb = i ? FVM_PATH_LINE : FVM_PATH_MOVE;
            command.x[0] = x[i];
            command.y[0] = y[i];
        }
        result = fvm_path_add(path, &command);
    }
    return result == FVM_OK ? fvm_path_transform(path, &matrix) : result;
}


/* EN: Create one transformed mask group and reuse the caller's recording when present.
 * RU: Создать группу с преобразованной маской и по возможности использовать запись вызывающего. */
FVM_Result viewport_group(FVM_RasterSurface *surface, const FVM_PathBounds &box, const FVM_Affine &matrix,
    MaskRecording &temporary, FVM_MovieRaster *&recording, const SpatialRender *projection = 0)
{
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
    FVM_MovieRaster *picture = 0;
    FVM_Result result = fvm_movie_raster_mask(recording, &picture);
    FVM_Path *path = 0;
    if (result == FVM_OK)
    {
        result = fvm_path_create(&path);
    }
    OwnedPath owner(path);
    if (result == FVM_OK)
    {
        result = viewport_path(box, projection ? identity() : matrix, path);
    }
    OwnedPath projected(0);
    if (result == FVM_OK && projection)
    {
        result = spatial_fill_path(*projection, path, &projected.path);
    }
    const FVM_Path *mask_path = projected.path ? projected.path : path;
    if (result == FVM_OK)
    {
        const FVM_RasterColor opaque = {255, 255, 255, 255};
        result = fvm_movie_raster_path(picture, mask_path, opaque, 0, 0, false);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_PathBounds device;
    if (projection)
    {
        result = fvm_path_bounds(mask_path, &device);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else
    {
        device = project_box(box, matrix);
    }
    return fvm_movie_raster_masked_region(recording, picture, device, &recording);
}


/* [GC:] EN: Draw the backing of the local painted envelope before the object and its children.
 * RU: Нарисовать фон локальных границ перед содержимым объекта и его потомками. */
FVM_Result viewport_background(FVM_Context *context, FVM_Object *clip, FVM_Object *data,
    FVM_RasterSurface *surface, FVM_RasterSurface *coverage, FVM_MoviePathSink sink, void *sink_data,
    FVM_MovieRaster *recording, const FVM_Affine &matrix, const ColorAffine &transform,
    const SpatialRender *projection)
{
    const FVM_Value rgb = fvm_movieclip_viewport::value(*data, fvm_movieclip_viewport::Background);
    if (rgb.type != FVM_VALUE_NUMBER)
    {
        return FVM_OK;
    }
    fvm_preview_layers_discard(context->preview_layers);
    FVM_PathBounds box;
    bool any = false;
    FVM_Result result = bounds(context, clip, identity(), true, box, any, 0, true, false);
    if (result != FVM_OK || !any || !(box.x_max > box.x_min && box.y_max > box.y_min))
    {
        return result;
    }
    FVM_Path *path = 0;
    result = fvm_path_create(&path);
    OwnedPath owner(path);
    if (result == FVM_OK)
    {
        result = viewport_path(box, projection ? identity() : matrix, path);
    }
    OwnedPath projected(0);
    if (result == FVM_OK && projection)
    {
        result = spatial_fill_path(*projection, path, &projected.path);
    }
    const FVM_Path *background_path = projected.path ? projected.path : path;
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_RasterColor paint = color(rgb.number, FVM_MOVIECLIP_DIMENSION_PERCENT, transform);
    const bool antialias = context->stage_quality != FVM_STAGE_QUALITY_LOW;
    result = sink ? sink(sink_data, background_path, paint, 0, 0) : recording ?
        fvm_movie_raster_path(recording, background_path, paint, 0, 0, antialias) :
        fvm_path_draw_quality(background_path, surface, paint, 0, 0, antialias);
    if (result == FVM_OK && coverage)
    {
        const FVM_RasterColor opaque = {255, 255, 255, 255};
        result = fvm_path_draw_quality(background_path, coverage, opaque, 0, 0, antialias);
    }
    return result;
}


/* EN: Paint text selection behind authored outlines with the current transform.
 * RU: Нарисовать выделение текста под авторскими контурами с текущим преобразованием. */
FVM_Result render_snapshot_selection(FVM_Context *context, FVM_Object &data, const FVM_Affine &world,
                                    const ColorAffine &transform, FVM_RasterSurface *surface,
                                    FVM_MovieRaster *recording)
{
    FVM_Path *path = 0;
    double rgb = 0;
    FVM_Result result = fvm_avm2::snapshot_selection_path(data, world, path, rgb);
    OwnedPath retained(path);
    if (result == FVM_OK && path)
    {
        fvm_preview_layers_discard(context->preview_layers);
        const FVM_RasterColor paint = color(rgb, FVM_MOVIECLIP_DIMENSION_PERCENT, transform);
        const bool antialias = context->stage_quality != FVM_STAGE_QUALITY_LOW;
        result = recording ? fvm_movie_raster_path(recording, path, paint, 0, 0, antialias) :
            fvm_path_draw_quality(path, surface, paint, 0, 0, antialias);
    }
    return result;
}


/* EN: Composite a temporary viewport recording after the final paint or text pass.
 * RU: Объединить временную запись области после вывода геометрии или текста. */
FVM_Result finish_viewport(FVM_Context *context, MaskRecording &temporary, FVM_RasterSurface *surface, FVM_Result result)
{
    return result == FVM_OK && temporary.job ? fvm_movieclip_composite_owner(context, temporary.job, surface) : result;
}


#include "movieclip_text_images.inc"

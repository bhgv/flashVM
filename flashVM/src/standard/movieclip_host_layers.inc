/* Copyright (c) 2026 bhgv
 * EN: Capture opt-in direct MovieClip layers in local coordinates.
 * RU: Снять выбранные слои прямых MovieClip в локальных координатах.
 */

/* The opted-in rectangle belongs to the MovieClip instance, in local pixels. */
const char host_layer_width[] = "hostLayerWidth";     /* Width of the retained image. */
const char host_layer_height[] = "hostLayerHeight";   /* Height of the retained image. */
const char host_layer_opacity[] = "hostLayerOpacity"; /* Optional host alpha percentage. */


/* EN: Read plain instance metadata without invoking user accessors.
 * RU: Прочитать обычные поля экземпляра без вызова пользовательских аксессоров. */
bool layer_number(FVM_Object *clip, const char *name, double &out)
{
    const Properties::const_iterator field = clip->properties.find(name);
    if (field == clip->properties.end() || field->second.type != FVM_VALUE_NUMBER)
    {
        return false;
    }
    out = field->second.number;
    return true;
}


/* EN: Accept only a bounded, integral local texture dimension.
 * RU: Принять только целый размер локальной текстуры в заданном диапазоне. */
bool host_layer_extent(double value)
{
    return value >= 1 && value <= FVM_HOST_LAYER_MAX_EXTENT && std::floor(value) == value;
}


/* [GC:] EN: Reject mask dependencies and root effects that need the complete scene.
 * The VM retains clip and data through the caller's native barrier.
 * RU: Отклонить зависимости масок и эффекты корня, требующие всей сцены.
 * VM удерживает clip и data барьером вызывающего. */
FVM_Result host_layer_isolation(FVM_Context *context, FVM_Object *clip, FVM_Object *data)
{
    if (data->properties.find("clip_depth") != data->properties.end() ||
        data->properties.find("swf_blend") != data->properties.end() ||
        data->properties.find("swf_filters") != data->properties.end() ||
        data->properties.find("bitmap_attachment") != data->properties.end())
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *linked = 0;
    FVM_Result result = fvm_movieclip_mask_link(context, clip, false, linked);
    if (result != FVM_OK || linked)
    {
        return result == FVM_OK ? FVM_UNSUPPORTED : result;
    }
    result = fvm_movieclip_mask_link(context, clip, true, linked);
    if (result != FVM_OK || linked)
    {
        return result == FVM_OK ? FVM_UNSUPPORTED : result;
    }
    FVM_PathBounds rectangle;
    bool present = false;
    result = scale_grid_rect(context, clip, data, rectangle, present);
    return result == FVM_OK && present ? FVM_UNSUPPORTED : result;
}


/* [GC:] EN: Capture one selected clip without its scene pose, retaining authored
 * color. The borrowed output recording lives only through the sink call.
 * RU: Записать выбранный клип без его позиции на сцене, сохранив цвет Flash.
 * Заимствованная запись живёт до возврата из sink. */
FVM_Result capture_host_layer(FVM_Context *context, FVM_Object *clip, const ColorAffine &inherited,
    size_t &budget, FVM_MovieLayerSink sink, void *userdata)
{
    FVM_Object *data = 0;
    FVM_Result result = state(clip, data);
    if (result != FVM_OK || !data || data->owner != context)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    result = host_layer_isolation(context, clip, data);
    if (result != FVM_OK)
    {
        return result;
    }
    double width, height;
    if (!layer_number(clip, host_layer_width, width) || !host_layer_extent(width) ||
        !layer_number(clip, host_layer_height, height) || !host_layer_extent(height))
    {
        return FVM_UNSUPPORTED;
    }
    double alpha = 100;
    if (clip->properties.find(host_layer_opacity) != clip->properties.end() &&
        (!layer_number(clip, host_layer_opacity, alpha) || !(alpha >= 0 && alpha <= 100)))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_HostLayer layer = {};
    layer.width = (unsigned)width;
    layer.height = (unsigned)height;
    layer.opacity = component(alpha * 255 / 100);
    const size_t stride = (size_t)layer.width * 4;
    const size_t bytes = stride * layer.height;
    if (bytes > budget)
    {
        return FVM_UNSUPPORTED;
    }
    budget -= bytes;
    double visible = 0;
    result = numeric(context, clip, "_visible", visible);
    if (result != FVM_OK)
    {
        return result;
    }
    layer.visible = visible != 0;
    result = matrix(context, clip, layer.world);
    if (result != FVM_OK)
    {
        return result;
    }
    const double pose[] = {layer.world.xx, layer.world.yx, layer.world.xy, layer.world.yy,
        layer.world.x0, layer.world.y0};
    for (unsigned i = 0; i < sizeof(pose) / sizeof(pose[0]); ++i)
    {
        if (!(pose[i] >= -FLT_MAX && pose[i] <= FLT_MAX))
        {
            return FVM_UNSUPPORTED;
        }
    }
    ColorAffine color;
    result = display_color(context, clip, data, inherited, color);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_Affine local = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    FVM_RasterSurface extent = {0, layer.width, layer.height, stride};
    MaskRecording recording;
    recording.job = fvm_movie_raster_create(layer.width, layer.height, transparent);
    if (!recording.job)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = render(context, clip, &extent, color, 0, &local, 0, 0, 0, 0, recording.job);
    return result == FVM_OK ? sink(*recording.job, layer, userdata) : result;
}

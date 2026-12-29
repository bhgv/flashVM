/* Copyright (c) 2026 bhgv
 * EN: Identify native desktop panes before recording their descendants.
 * RU: Определять нативные панели до записи их потомков.
 */

/* EN: Raw owner-published bounds and the optional identity of a reusable pane.
 * RU: Границы, опубликованные владельцем, и необязательная идентичность панели. */
struct DesktopCaptureTag
{
    int key;                    /* Positive pane key or a negative composition band. */
    double width, height;       /* Pane dimensions before projection. */
    double header;              /* Local height of the title strip. */
    FVM_DesktopPaneStamp stamp; /* Reuse inputs measured on the owner. */
};


/* EN: Read raw metadata without calling ActionScript accessors.
 * RU: Прочитать исходные метаданные без вызова ActionScript. */
double desktop_capture_number(const FVM_Object &clip, const char *name)
{
    const Properties::const_iterator value = clip.properties.find(name);
    return value != clip.properties.end() && value->second.type == FVM_VALUE_NUMBER ? value->second.number : 0;
}


/* EN: Identify a marked pane and its inherited visual state at this capture boundary.
 * RU: Определить отмеченную панель и её наследуемые параметры в точке записи. */
DesktopCaptureTag desktop_capture_tag(FVM_Context *context, FVM_Object *clip, FVM_MovieRaster *recording,
    const ColorAffine &color, bool eligible)
{
    DesktopCaptureTag tag = {};
    if (!recording)
    {
        return tag;
    }
    const double key = desktop_capture_number(*clip, "_dragRasterKey");
    if (!(key >= FVM_DESKTOP_RASTER_INDICATOR && key <= FVM_DESKTOP_RASTER_MAX_KEY) || !key || key != std::floor(key))
    {
        return tag;
    }
    tag.key = (int)key;
    tag.width = desktop_capture_number(*clip, "_dragRasterWidth");
    tag.height = desktop_capture_number(*clip, "_dragRasterHeight");
    tag.header = desktop_capture_number(*clip, "_dragRasterHeader");
    tag.stamp.retain_pixels = key > 0 && eligible && desktop_capture_number(*clip, "_retainPanePixels") == 1;
    if (key > 0 && eligible && fvm_movie_raster_tracks_pane(recording))
    {
        tag.stamp.identity = fvm_debug_clip_id(context, clip);
        tag.stamp.quality = context->stage_quality;
        if (tag.key == FVM_DESKTOP_RASTER_PROJECT_ROWS)
        {
            const double revision = desktop_capture_number(*clip, "_projectRowsRevision");
            if (revision >= 1 && revision <= 4294967295.0 && revision == std::floor(revision))
            {
                tag.stamp.revision = (unsigned long)revision;
            }
            else
            {
                tag.stamp.identity = 0;
            }
        }
        for (unsigned i = 0; i < 4; ++i)
        {
            tag.stamp.multiply[i] = color.multiply[i];
            tag.stamp.add[i] = color.add[i];
        }
    }
    return tag;
}


/* EN: Certify the editor's clipped line-number column with the revision published after paint.
 * RU: Подтвердить отсечённую колонку номеров по ревизии, опубликованной после отрисовки. */
FVM_RasterCache *source_gutter_cache(FVM_Context &context, FVM_Object &clip, const FVM_Object &data, FVM_MovieRaster *recording,
    const FVM_Affine &world, const ColorAffine &color, const double (&scroll)[4], FVM_OpaqueCropStamp &stamp)
{
    unsigned width, height;
    if (!fvm_movie_raster_extent(recording, width, height) || world.xy || world.yx ||
        !(world.xx > 0 && world.yy > 0) || scroll[0] || scroll[1])
    {
        return 0;
    }
    const double revision = desktop_capture_number(data, "sourceGutterRevision");
    if (!(revision >= 1 && revision <= 4294967295.0) || revision != std::floor(revision))
    {
        return 0;
    }
    for (unsigned i = 0; i < 4; ++i)
    {
        if (color.add[i] || color.multiply[i] != 1)
        {
            return 0;
        }
    }
    const FVM_PathBounds box = {world.x0, world.y0, world.x0 + scroll[2] * world.xx, world.y0 + scroll[3] * world.yy};
    if (!(box.x_min >= 0 && box.y_min >= 0 && box.x_max <= width && box.y_max <= height))
    {
        return 0;
    }
    stamp.identity = fvm_debug_clip_id(&context, &clip);
    stamp.revision = (unsigned long)revision;
    stamp.quality = context.stage_quality;
    stamp.scale_x = world.xx;
    stamp.scale_y = world.yy;
    stamp.box = box;
    if (!context.text_row_cache)
    {
        context.text_row_cache = fvm_raster_cache_create(context.runtime->config.memory_limit_bytes, true);
    }
    return context.text_row_cache;
}

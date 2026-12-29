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

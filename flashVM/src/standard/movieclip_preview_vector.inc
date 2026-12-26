/* Copyright (c) 2026 bhgv
 * EN: Identify unchanged private drawings before capturing a preview layer.
 * RU: Определять неизменные внутренние контуры до захвата слоя предпросмотра.
 */
const unsigned preview_max_paths = 128; /* Bound the per-layer metadata on the render stack. */


/* EN: Keep the compatibility check on device-dependent and patterned strokes local to the painter.
 * RU: Проверить совместимость экранных и текстурных обводок на уровне рисования. */
bool preview_solid_part(FVM_Object &part)
{
    if (part.properties.find("mesh") != part.properties.end() ||
        part.properties.find("bitmap") != part.properties.end() ||
        part.properties.find("gradient") != part.properties.end() ||
        part.properties.find("lineBitmap") != part.properties.end() ||
        part.properties.find("lineGradient") != part.properties.end())
    {
        return false;
    }
    const Properties::const_iterator stroke = part.properties.find("stroke");
    if (stroke == part.properties.end() || stroke->second.type != FVM_VALUE_NUMBER)
    {
        return false;
    }
    if (stroke->second.number == 0)
    {
        return true;
    }
    const Properties::const_iterator width = part.properties.find("width");
    unsigned scale = FVM_STROKE_SCALE_NORMAL, hint = 0, join = FVM_STROKE_JOIN_ROUND;
    FVM_StrokeCaps caps;
    double miter = FVM_STROKE_MITER_DEFAULT_LIMIT;
    return width != part.properties.end() && width->second.type == FVM_VALUE_NUMBER && width->second.number > 0 &&
        stroke_selectors(&part, caps, join, miter, scale, hint) == FVM_OK &&
        scale == FVM_STROKE_SCALE_NORMAL && !hint;
}


/* [GC:] EN: Key each immutable paint and its append-only command prefix. A new
 * drawing or morph publishes new records. Graphics rollback removes only a suffix,
 * and subsequent appends publish new command identities even at the same length.
 * RU: Ключ включает неизменную краску и префикс дописываемых команд. Рисование
 * и морфинг публикуют новые записи. Откат Graphics отсекает только хвост,
 * а новые команды получают другие идентификаторы даже при равной длине. */
bool preview_path_ids(FVM_Context *context, FVM_Object *paths, unsigned long *ids)
{
    for (Slots::const_iterator i = paths->indexed.begin(); i != paths->indexed.end(); ++i)
    {
        FVM_Object *part = i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
        FVM_Object *commands = 0;
        if (!part || part->owner != context || !preview_solid_part(*part) ||
            private_object(part, "commands", commands) != FVM_OK || !commands || commands->owner != context)
        {
            return false;
        }
        const unsigned long count = static_cast<unsigned long>(commands->indexed.size());
        const Slots::const_iterator last = count ? commands->indexed.find(count - 1) : commands->indexed.end();
        if (last == commands->indexed.end() || last->second.type != FVM_VALUE_OBJECT)
        {
            return false;
        }
        const unsigned long paint = fvm_debug_watch_identity(context, part);
        const unsigned long end = fvm_debug_watch_identity(context, last->second.object);
        if (!paint || !end)
        {
            return false;
        }
        *ids++ = paint;
        *ids++ = count;
        *ids++ = end;
    }
    return true;
}


/* EN: Borrow private render inputs for a synchronous cache-miss capture.
 * RU: Заимствовать параметры рендера для синхронного захвата при промахе кэша. */
struct PreviewVectorCapture
{
    FVM_Context *context;      /* Active owner, held by the render barrier. */
    FVM_Object *paths;         /* Private path table rooted by the clip. */
    const ColorAffine *color;  /* Current inherited affine color. */
    FVM_RasterSurface *target; /* Borrowed renderer target for the capture call. */
};


/* EN: Record one clip's own solid paints in local coordinates.
 * RU: Записать собственные сплошные контуры клипа в локальных координатах. */
FVM_Result capture_preview_vector(FVM_MovieRaster &local, void *data)
{
    PreviewVectorCapture &input = *static_cast<PreviewVectorCapture *>(data);
    const FVM_Affine origin = {1, 0, 0, 1, 0, 0};
    return render_vector_paints(input.context, input.paths, origin, *input.color, input.target,
        0, 0, 0, &local, false);
}


/* [GC:] EN: Compare local geometry and inherited color, then compose using the current pose.
 * RU: Сравнить локальные контуры и унаследованный цвет, затем наложить слой по текущей матрице. */
FVM_Result render_preview_vector(FVM_Context *context, FVM_Object *clip, FVM_Object *paths,
    const FVM_Affine &world, const ColorAffine &color, FVM_RasterSurface *target)
{
    const size_t count = paths->indexed.size();
    if (!target || !count || count > preview_max_paths)
    {
        return FVM_UNSUPPORTED;
    }
    unsigned long ids[1 + 3 * preview_max_paths];
    ids[0] = context->stage_quality;
    if (!preview_path_ids(context, paths, ids + 1))
    {
        return FVM_UNSUPPORTED;
    }
    const size_t ids_size = (1 + 3 * count) * sizeof(ids[0]);
    const size_t color_size = sizeof(color.multiply) + sizeof(color.add);
    unsigned char key[sizeof(ids) + sizeof(color.multiply) + sizeof(color.add)];
    std::memcpy(key, ids, ids_size);
    std::memcpy(key + ids_size, color.multiply, sizeof(color.multiply));
    std::memcpy(key + ids_size + sizeof(color.multiply), color.add, sizeof(color.add));
    PreviewVectorCapture input = {context, paths, &color, target};
    return fvm_preview_layer_draw(*context->preview_layers, fvm_debug_watch_identity(context, clip),
        key, ids_size + color_size, capture_preview_vector, &input, world, *target);
}

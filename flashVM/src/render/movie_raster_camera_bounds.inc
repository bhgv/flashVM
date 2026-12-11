/* Copyright (c) 2026 bhgv
 * EN: Locate the table and simple outline in an immutable painter recording.
 * RU: Найти стол и рамку в независимой записи команд рисования.
 */

/* EN: Identify the moving range and the separately painted fixed outline.
 * RU: Найти подвижный диапазон и отдельно рисуемую рамку на неподвижном слое. */
bool camera_marks(const FVM_MovieRaster &base, const RasterMark **table, const RasterMark **indicator)
{
    *table = *indicator = 0;
    for (size_t i = 0; i < base.marks.size(); ++i)
    {
        const RasterMark &mark = base.marks[i];
        if (mark.key == FVM_DESKTOP_RASTER_WINDOWS)
        {
            if (*table)
            {
                return false;
            }
            *table = &mark;
        }
        else if (mark.key == FVM_DESKTOP_RASTER_INDICATOR)
        {
            if (*indicator)
            {
                return false;
            }
            *indicator = &mark;
        }
    }
    return *table && *indicator && (*table)->end <= (*indicator)->first;
}


/* EN: Bound the simple minimap indicator, or keep the full-frame path for effects.
 * RU: Ограничить простой контур миникарты. Для эффектов сохранить полный кадр. */
static bool camera_indicator_bounds(const FVM_MovieRaster &record, size_t first, size_t end, int rect[4])
{
    for (size_t i = first; i < end; ++i)
    {
        if (record.paints[i]->kind != Solid)
        {
            return false;
        }
    }
    std::memset(rect, 0, sizeof(int) * 4);
    if (first == end)
    {
        return true;
    }
    const FVM_PathBounds box = measure_paints(record, first, end).coverage;
    const double edges[] = {std::floor(box.x_min) - 2, std::floor(box.y_min) - 2,
        std::ceil(box.x_max) + 2, std::ceil(box.y_max) + 2};
    for (unsigned i = 0; i < 4; ++i)
    {
        const double limit = i % 2 ? record.height : record.width;
        rect[i] = (int)(std::max)(0.0, (std::min)(limit, edges[i]));
    }
    return true;
}

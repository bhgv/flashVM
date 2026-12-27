/* Copyright (c) 2026 bhgv
 * EN: Size the work rectangle of a displacement map or reusable bitmap layer.
 * RU: Определение рабочего прямоугольника карты смещения или кэша растра.
 */

namespace
{

#define FVM_FILTER_RASTER_MAX_SIDE 4096U /* Largest scratch axis accepted by native path replay. */


/* EN: Track geometry for map alignment and a conservative rendered extent for allocation.
 * RU: Хранить геометрию привязки карты и консервативные границы отрисовки для буфера. */
struct LayerBounds
{
    FVM_PathBounds geometry; /* Bounds before filter expansion, including transparent bitmap margins. */
    FVM_PathBounds coverage; /* Bounds covering source and all filter output pixels. */
};


/* EN: Check that the measured box covers a nonempty region.
 * RU: Проверить, что измеренный прямоугольник покрывает непустую область. */
bool area(const FVM_PathBounds &box)
{
    return box.x_min < box.x_max && box.y_min < box.y_max;
}


/* EN: Enclose two nonempty boxes, allowing total to start empty.
 * RU: Объединить непустые прямоугольники, учитывая начальную пустую область total. */
void include_bounds(FVM_PathBounds &total, const FVM_PathBounds &next)
{
    if (!area(next))
    {
        return;
    }
    if (!area(total))
    {
        total = next;
        return;
    }
    total.x_min = total.x_min < next.x_min ? total.x_min : next.x_min;
    total.y_min = total.y_min < next.y_min ? total.y_min : next.y_min;
    total.x_max = total.x_max > next.x_max ? total.x_max : next.x_max;
    total.y_max = total.y_max > next.y_max ? total.y_max : next.y_max;
}


/* EN: Limit one box to the intersection with its explicit clipping rectangle.
 * RU: Ограничить область пересечением с явным прямоугольником отсечения. */
void limit_bounds(FVM_PathBounds &box, const FVM_PathBounds &clip)
{
    box.x_min = box.x_min > clip.x_min ? box.x_min : clip.x_min;
    box.y_min = box.y_min > clip.y_min ? box.y_min : clip.y_min;
    box.x_max = box.x_max < clip.x_max ? box.x_max : clip.x_max;
    box.y_max = box.y_max < clip.y_max ? box.y_max : clip.y_max;
}


/* EN: Enlarge a box by the supplied nonnegative horizontal and vertical margins.
 * RU: Расширить область на неотрицательные горизонтальные и вертикальные поля. */
void grow_bounds(FVM_PathBounds &box, double horizontal, double vertical)
{
    box.x_min -= horizontal;
    box.y_min -= vertical;
    box.x_max += horizontal;
    box.y_max += vertical;
}


/* EN: Move a bounding box by the replay translation, without changing its extent.
 * RU: Перенести область на сдвиг отрисовки, сохраняя её размеры. */
void offset_bounds(FVM_PathBounds &box, double x, double y)
{
    box.x_min += x;
    box.y_min += y;
    box.x_max += x;
    box.y_max += y;
}


/* EN: Project the four corners of a local box to a device-space bounding box.
 * RU: Построить экранные границы по четырём преобразованным углам локальной области. */
FVM_PathBounds projected(const FVM_PathBounds &local, const FVM_Affine &matrix)
{
    const double x[] = {local.x_min, local.x_max};
    const double y[] = {local.y_min, local.y_max};
    FVM_PathBounds out;
    for (unsigned row = 0; row < 2; ++row)
    {
        for (unsigned col = 0; col < 2; ++col)
        {
            const double px = matrix.xx * x[col] + matrix.xy * y[row] + matrix.x0;
            const double py = matrix.yx * x[col] + matrix.yy * y[row] + matrix.y0;
            if (!row && !col)
            {
                out.x_min = out.x_max = px;
                out.y_min = out.y_max = py;
            }
            else
            {
                out.x_min = px < out.x_min ? px : out.x_min;
                out.y_min = py < out.y_min ? py : out.y_min;
                out.x_max = px > out.x_max ? px : out.x_max;
                out.y_max = py > out.y_max ? py : out.y_max;
            }
        }
    }
    return out;
}


/* EN: Accumulate the furthest coverage of the ordered filters without shifting map geometry.
 * RU: Учесть поля последовательных фильтров без смещения геометрии карты. */
void filter_coverage(FVM_PathBounds &box, const fvm_detail::vector<FVM_DisplayFilter> &filters)
{
    if (!area(box))
    {
        return;
    }
    for (size_t i = 0; i < filters.size(); ++i)
    {
        const FVM_DisplayFilter &filter = filters[i];
        if (filter.kind == FVM_FILTER_SHADER)
        {
            /* EN: Expand only positive margins for conservative allocation.
             * Cropping happens at the filter's actual pixel publication.
             * RU: Для консервативного выделения учесть лишь положительные поля.
             * Обрезка выполняется при фактической публикации пикселей фильтра. */
            const FVM_PbjFilterExtensions &ext = filter.shader_extensions;
            box.x_min -= ext.left > 0 ? ext.left : 0;
            box.y_min -= ext.top > 0 ? ext.top : 0;
            box.x_max += ext.right > 0 ? ext.right : 0;
            box.y_max += ext.bottom > 0 ? ext.bottom : 0;
            continue;
        }
        if (filter.kind == FVM_FILTER_DISPLACEMENT || filter.kind == FVM_FILTER_COLOR_MATRIX ||
            filter.kind == FVM_FILTER_CONVOLUTION)
        {
            continue;
        }
        unsigned radius_x, radius_y;
        double dx, dy;
        fvm_display_shade_extent(filter, radius_x, radius_y, dx, dy);
        grow_bounds(box, radius_x + std::ceil(std::fabs(dx)), radius_y + std::ceil(std::fabs(dy)));
    }
}


/* EN: Measure copied paints before replay, accounting for clips and nested filter coverage.
 * RU: Измерить записанные команды с учётом отсечения и полей вложенных фильтров. */
LayerBounds measure_paints(const FVM_MovieRaster &job, size_t first = 0, size_t end = (size_t)-1)
{
    LayerBounds total = {{0, 0, 0, 0}, {0, 0, 0, 0}};
    const size_t last = (std::min)(end, job.paints.size());
    for (size_t i = first; i < last; ++i)
    {
        const Paint &paint = *job.paints[i];
        LayerBounds next;
        if (paint.group)
        {
            const PaintGroup &group = *paint.group;
            next = measure_paints(*group.content);
            filter_coverage(next.coverage, group.filters);
            if (group.cropped)
            {
                limit_bounds(next.geometry, group.crop);
                limit_bounds(next.coverage, group.crop);
            }
        }
        else if (paint.kind == FrozenPane)
        {
            const FVM_PathBounds box = {(double)paint.frozen_x, (double)paint.frozen_y,
                paint.frozen_x + (double)paint.frozen->surface.width,
                paint.frozen_y + (double)paint.frozen->surface.height};
            next.geometry = box;
            next.coverage = box;
        }
        else
        {
            if (!paint.path || fvm_path_bounds(paint.path, &next.geometry) != FVM_OK)
            {
                continue;
            }
            if (paint.kind == Text)
            {
                const FVM_TextFieldScrollInfo &view = paint.viewport;
                const FVM_PathBounds clip = {view.clip_x, view.clip_y, view.clip_x + view.clip_width,
                    view.clip_y + view.clip_height};
                next.geometry = projected(next.geometry, paint.matrix);
                limit_bounds(next.geometry, projected(clip, paint.matrix));
            }
            const double radius = paint.width * 0.5;
            grow_bounds(next.geometry, radius, radius);
            next.coverage = next.geometry;
            const double factor = fvm_stroke_extent_factor(paint.cap, paint.join, paint.miter_limit);
            const double extra = radius * (factor - 1.0);
            grow_bounds(next.coverage, extra, extra);
            if (paint.width > 0 && (paint.join == FVM_STROKE_JOIN_MITER || paint.cap.start != paint.cap.end))
            {
                FVM_PathBounds stroke;
                int has_segments = 0;
                if (fvm_path_stroke_bounds_style(paint.path, paint.width, paint.cap, paint.join, &stroke,
                        &has_segments, paint.miter_limit) == FVM_OK && has_segments)
                {
                    next.coverage = stroke;
                }
            }
        }
        include_bounds(total.geometry, next.geometry);
        include_bounds(total.coverage, next.coverage);
    }
    return total;
}


/* EN: Replay an effect rectangle at its source origin, then blend its viewport intersection.
 * RU: Отрисовать область эффекта в исходных координатах, затем наложить видимую часть. */
struct FilterTile
{
    int x;                  /* Left edge in destination coordinates, possibly offscreen. */
    int y;                  /* Top edge in destination coordinates, possibly offscreen. */
    unsigned width;         /* Scratch width in pixels. */
    unsigned height;        /* Scratch height in pixels. */
    FVM_FilterRect visible; /* Half-open intersection with the destination surface. */
};


/* EN: Fit a work plane within the layer budget. Allow filters on leaf paints
 * to sample the complete source before clipping output to the viewport.
 * RU: Подобрать растр в пределах лимита слоя. Позволить фильтрам простых
 * команд прочитать исходный растр до отсечения результата границами окна. */
bool effect_tile(const PaintGroup &group, const FVM_RasterSurface &target,
    int x, int y, bool in_layer, size_t budget, bool leaf, FilterTile &tile, FVM_PathBounds &geometry)
{
    bool mapped = false;
    bool shader = false;
    for (size_t i = 0; i < group.filters.size(); ++i)
    {
        mapped = mapped || !group.filters[i].map_pixels.empty();
        shader = shader || group.filters[i].kind == FVM_FILTER_SHADER;
    }
    const bool full_source = mapped || shader || (leaf && !group.filters.empty());
    if (!full_source && !(leaf && group.cache))
    {
        return false;
    }

    LayerBounds bounds = measure_paints(*group.content);
    if (mapped)
    {
        geometry = area(bounds.geometry) ? bounds.geometry : bounds.coverage;
        offset_bounds(geometry, x, y);
        const double map_width = std::ceil(geometry.x_max) - std::floor(geometry.x_min);
        const double map_height = std::ceil(geometry.y_max) - std::floor(geometry.y_min);
        if (!area(geometry) || !(map_width <= FVM_DISPLACEMENT_MAX_SIDE && map_height <= FVM_DISPLACEMENT_MAX_SIDE))
        {
            return false;
        }
    }

    filter_coverage(bounds.coverage, group.filters);
    offset_bounds(bounds.coverage, x, y);
    const FVM_PathBounds destination = {0, 0, static_cast<double>(target.width), static_cast<double>(target.height)};
    if (in_layer && group.blend == FVM_BLEND_ALPHA)
    {
        /* EN: Transparent source outside the shape clears an Alpha layer.
         * RU: Прозрачный источник вне фигуры очищает слой Alpha. */
        include_bounds(bounds.coverage, destination);
    }
    if (!full_source)
    {
        limit_bounds(bounds.coverage, destination);
    }
    const double left = std::floor(bounds.coverage.x_min);
    const double top = std::floor(bounds.coverage.y_min);
    const double right = std::ceil(bounds.coverage.x_max);
    const double bottom = std::ceil(bounds.coverage.y_max);
    const double width = right - left, height = bottom - top;
    if (!(width > 0 && width <= FVM_FILTER_RASTER_MAX_SIDE && height > 0 && height <= FVM_FILTER_RASTER_MAX_SIDE))
    {
        return false;
    }
    if (group.cache_only && height > FVM_BITMAP_CACHE_PIXEL_BYTES / 4U / static_cast<unsigned>(width))
    {
        return false;
    }
    const FVM_FilterRect overlap = {crop_pixel(left, target.width), crop_pixel(top, target.height),
        crop_pixel(right, target.width), crop_pixel(bottom, target.height)};
    if (overlap.left >= overlap.right || overlap.top >= overlap.bottom)
    {
        tile.visible = overlap;
        return true;
    }
    if (height > budget / 4U / static_cast<unsigned>(width) ||
        left < INT_MIN || right > INT_MAX || top < INT_MIN || bottom > INT_MAX ||
        x - left < INT_MIN || x - left > INT_MAX || y - top < INT_MIN || y - top > INT_MAX)
    {
        return false;
    }
    tile.x = static_cast<int>(left);
    tile.y = static_cast<int>(top);
    tile.width = static_cast<unsigned>(width);
    tile.height = static_cast<unsigned>(height);
    tile.visible = overlap;
    return true;
}


/* EN: Borrow a rectangular subview of a raster with the original row stride.
 * RU: Заимствовать прямоугольный участок растра с исходным шагом строки. */
FVM_RasterSurface filter_view(const FVM_RasterSurface &surface, unsigned left, unsigned top, unsigned width,
    unsigned height)
{
    const FVM_RasterSurface view = {surface.pixels + top * surface.stride + left * 4U, width, height, surface.stride};
    return view;
}
}

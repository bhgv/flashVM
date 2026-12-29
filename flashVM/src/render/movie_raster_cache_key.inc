/* Copyright (c) 2026 bhgv
 * EN: Compare detached raster inputs by complete, bounded binary keys.
 * RU: Сравнение независимых команд по полному двоичному ключу ограниченного размера.
 */

namespace
{


/* EN: Accumulate exact replay inputs without pointers, structure padding, or unbounded copies.
 * RU: Записать параметры отрисовки без указателей, заполнителя структур и неограниченного копирования. */
class PaintKey
{
    fvm_detail::vector<unsigned char> &bytes_; /* Destination key, borrowed until construction ends. */
    size_t reserved_;                         /* Actual byte capacity reserved by this builder. */
    bool complete_;                           /* Cleared if the input exceeds the key budget. */

  public:


    /* EN: Prepare an empty key builder. / RU: Подготовить сборку пустого ключа. */
    explicit PaintKey(fvm_detail::vector<unsigned char> &bytes) : bytes_(bytes), reserved_(0), complete_(true)
    {
    }


    /* EN: Append initialized bytes within the per-key bound. / RU: Добавить байты в пределах лимита ключа. */
    void append(const void *source, size_t count)
    {
        const size_t start = bytes_.size();
        if (count > FVM_BITMAP_CACHE_KEY_BYTES - start)
        {
            complete_ = false;
        }
        if (!complete_ || !count)
        {
            return;
        }
        const size_t end = start + count;
        if (end > reserved_)
        {
            const size_t doubled = reserved_ * 2;
            reserved_ = end > doubled ? end : doubled;
            if (reserved_ > FVM_BITMAP_CACHE_KEY_BYTES)
            {
                reserved_ = FVM_BITMAP_CACHE_KEY_BYTES;
            }
            bytes_.reserve(reserved_);
        }
        bytes_.resize(end);
        std::memcpy(bytes_.begin() + start, source, count);
    }


    /* EN: Append one initialized scalar in the native representation.
     * RU: Добавить одно инициализированное число в нативном представлении. */
    template <class T> void scalar(const T &value)
    {
        append(&value, sizeof(value));
    }


    /* EN: Return whether the accumulated key can be used. / RU: Проверить пригодность ключа. */
    bool complete() const
    {
        return complete_;
    }
};


/* EN: Record all used RGBA components. / RU: Записать все компоненты RGBA. */
void key_color(PaintKey &key, FVM_RasterColor color)
{
    const unsigned char rgba[] = {color.r, color.g, color.b, color.a};
    key.append(rgba, sizeof(rgba));
}


/* EN: Record an affine projection relative to the work plane's integer origin.
 * RU: Записать преобразование относительно целого начала рабочего слоя. */
void key_matrix(PaintKey &key, const FVM_Affine &matrix, int x, int y)
{
    const double values[] = {matrix.xx, matrix.yx, matrix.xy, matrix.yy, matrix.x0 + x, matrix.y0 + y};
    key.append(values, sizeof(values));
}


/* EN: Record active path coordinates with the same integer shift as raster replay.
 * RU: Записать используемые координаты контура со сдвигом, применяемым при отрисовке. */
bool key_path(PaintKey &key, const FVM_Path *path, int x, int y)
{
    const size_t count = fvm_path_count(path);
    key.scalar(count);
    for (size_t i = 0; key.complete() && i < count; ++i)
    {
        FVM_PathCommand command;
        if (fvm_path_get(path, i, &command) != FVM_OK)
        {
            return false;
        }
        key.scalar(command.verb);
        const unsigned coordinates = command.verb == FVM_PATH_CLOSE ? 0 : command.verb == FVM_PATH_CUBIC ? 3 :
            command.verb == FVM_PATH_QUADRATIC ? 2 : 1;
        for (unsigned point = 0; point < coordinates; ++point)
        {
            const double xy[] = {command.x[point] + x, command.y[point] + y};
            key.append(xy, sizeof(xy));
        }
    }
    return key.complete();
}


/* EN: Record exact sampling inputs and immutable pixels. Resolve a small
 * deferred image on the raster worker before building its key.
 * RU: Записать параметры выборки и неизменяемые пиксели. Для небольшого
 * отложенного изображения получить растр в рабочем потоке. */
bool key_bitmap(PaintKey &key, const Paint &paint, int x, int y)
{
    key_matrix(key, paint.bitmap.matrix, x, y);
    key.scalar(paint.bitmap.repeat);
    key.scalar(paint.bitmap.smoothing);
    key.append(paint.bitmap.multiply, sizeof(paint.bitmap.multiply));
    key.append(paint.bitmap.add, sizeof(paint.bitmap.add));
    FVM_RasterSurface image = paint.image;
    if (paint.deferred && (!image.width ||
        image.height > FVM_BITMAP_CACHE_KEY_BYTES / 4U / image.width ||
        fvm_deferred_raster_surface(paint.deferred, &image) != FVM_OK))
    {
        return false;
    }
    key.scalar(image.width);
    key.scalar(image.height);
    key.scalar(image.stride);
    const size_t count = paint.deferred ? image.stride * image.height : paint.pixels.size();
    key.scalar(count);
    key.append(image.pixels, count);
    return key.complete();
}


/* EN: Record a copied gradient ramp, including working color space and post-transform.
 * RU: Записать скопированный градиент, его цветовое пространство и преобразование цвета. */
void key_gradient(PaintKey &key, const Paint &paint, int x, int y)
{
    key_matrix(key, paint.gradient.matrix, x, y);
    key.scalar(paint.gradient.type);
    key.scalar(paint.spread);
    key.scalar(paint.interpolation);
    key.scalar(paint.focal);
    key.append(paint.gradient.multiply, sizeof(paint.gradient.multiply));
    key.append(paint.gradient.add, sizeof(paint.gradient.add));
    key.scalar(paint.gradient.count);
    for (size_t i = 0; i < paint.gradient.count; ++i)
    {
        key.scalar(paint.stops[i].ratio);
        key_color(key, paint.stops[i].color);
    }
}


/* EN: Record one native paint's complete input, excluding context and allocation identities.
 * RU: Записать все параметры нативной команды без идентификаторов контекста и выделений. */
bool key_paint(PaintKey &key, const Paint &paint, int x, int y)
{
    /* EN: Mesh UVT and inverse paint homographies are not represented in
     * the affine outline cache key. Keep direct replay, not stale pixels.
     * RU: UVT mesh и обратные гомографии заливки не представлены в affine
     * ключе контура. Использовать replay без устаревших пикселей. */
    if (paint.kind == Mesh || paint.kind == FrozenPane || paint.projective)
    {
        return false;
    }
    key.scalar(paint.kind);
    key.scalar(paint.width);
    key.scalar(paint.even_odd);
    key.scalar(paint.antialias);
    key.scalar(paint.cap.start);
    key.scalar(paint.cap.end);
    key.scalar(paint.join);
    key.scalar(paint.miter_limit);
    const bool text = paint.kind == Text;
    if (!key_path(key, paint.path, text ? 0 : x, text ? 0 : y))
    {
        return false;
    }
    switch (paint.kind)
    {
    case Solid:
        key_color(key, paint.color);
        break;
    case Bitmap:
        return key_bitmap(key, paint, x, y);
    case Gradient:
        key_gradient(key, paint, x, y);
        break;
    case Text:
    {
        key_matrix(key, paint.matrix, x, y);
        key_color(key, paint.color);
        const FVM_TextFieldScrollInfo &view = paint.viewport;
        const double clip[] = {view.clip_x, view.clip_y, view.clip_width, view.clip_height};
        key.append(clip, sizeof(clip));
        key.scalar(paint.memory_limit);
        key.scalar(paint.row_cache != 0);
        key.scalar(paint.row_ends.size());
        key.append(paint.row_ends.begin(), paint.row_ends.size() * sizeof(size_t));
        break;
    }
    default:
        return false;
    }
    return key.complete();
}


/* EN: Record all filter settings and copied map pixels in authored order.
 * RU: Записать все параметры фильтра и скопированные пиксели карты в авторском порядке. */
void key_filter(PaintKey &key, const FVM_DisplayFilter &filter)
{
    const unsigned values[] = {filter.kind, filter.passes, filter.inner, filter.knockout, filter.composite,
        filter.on_top, filter.clamp, filter.preserve_alpha, filter.columns, filter.rows};
    const double scalars[] = {filter.blur_x, filter.blur_y, filter.distance, filter.angle, filter.strength, filter.divisor,
        filter.bias};
    key.append(values, sizeof(values));
    key.append(scalars, sizeof(scalars));
    key_color(key, filter.colors[0]);
    key_color(key, filter.colors[1]);
    key.scalar(filter.stops.size());
    for (size_t i = 0; i < filter.stops.size(); ++i)
    {
        key.scalar(filter.stops[i].ratio);
        key_color(key, filter.stops[i].color);
    }
    key.scalar(filter.matrix.size());
    key.append(filter.matrix.begin(), filter.matrix.size() * sizeof(double));
    if (filter.kind == FVM_FILTER_SHADER)
    {
        key.scalar(filter.shader_code.size());
        key.append(filter.shader_code.begin(), filter.shader_code.size());
        key.scalar(filter.shader_input.size());
        key.append(filter.shader_input.begin(), filter.shader_input.size() * sizeof(double));
        key.scalar(filter.shader_coordinate);
        key.scalar(filter.shader_source);
        key.scalar(filter.shader_extensions.left);
        key.scalar(filter.shader_extensions.top);
        key.scalar(filter.shader_extensions.right);
        key.scalar(filter.shader_extensions.bottom);
        key.scalar(filter.shader_textures.size());
        for (size_t i = 0; key.complete() && i < filter.shader_textures.size(); ++i)
        {
            const FVM_DisplayShaderTexture &texture = filter.shader_textures[i];
            key.scalar(texture.index);
            key.scalar(texture.width);
            key.scalar(texture.height);
            key.scalar(texture.channels);
            key.scalar(texture.cells.size());
            key.append(texture.cells.begin(), texture.cells.size() * sizeof(float));
        }
    }
    if (filter.kind == FVM_FILTER_DISPLACEMENT)
    {
        const FVM_Displacement &map = filter.displacement;
        const long integers[] = {map.map_x, map.map_y, map.component_x, map.component_y};
        const double scales[] = {map.scale_x, map.scale_y, filter.view_scale.x, filter.view_scale.y};
        key.append(integers, sizeof(integers));
        key.append(scales, sizeof(scales));
        key.scalar(map.mode);
        key_color(key, map.color);
        key.scalar(filter.map_width);
        key.scalar(filter.map_height);
        key.append(filter.map_pixels.begin(), filter.map_pixels.size());
    }
}


/* EN: Record nested effects and masks in paint order. Decline optional groups
 * whose fallback depends on successful allocation.
 * RU: Записать вложенные эффекты и маски в порядке отрисовки. Пропустить
 * необязательные группы с резервным режимом при нехватке памяти. */
bool key_replay_range(PaintKey &key, const FVM_MovieRaster &job, size_t first, size_t end, int x, int y)
{
    key.scalar(job.isolated);
    key.scalar(job.silhouette);
    key.scalar(end - first);
    for (size_t i = first; key.complete() && i < end; ++i)
    {
        const Paint &paint = *job.paints[i];
        if (paint.opaque_crop)
        {
            const unsigned stamp = UINT_MAX;
            key.scalar(stamp);
            key.scalar(x);
            key.scalar(y);
            key.scalar(paint.opaque_crop->key.size());
            key.append(paint.opaque_crop->key.begin(), paint.opaque_crop->key.size());
            continue;
        }
        if (!paint.group)
        {
            if (!key_paint(key, paint, x, y))
            {
                return false;
            }
            continue;
        }
        const PaintGroup &child = *paint.group;
        if (child.cache_only)
        {
            return false;
        }
        key.scalar(paint.kind);
        key.scalar(child.blend);
        key.scalar(child.cache != 0);
        key.scalar(child.cropped);
        if (child.cropped)
        {
            const double crop[] = {child.crop.x_min + x, child.crop.y_min + y,
                child.crop.x_max + x, child.crop.y_max + y};
            key.append(crop, sizeof(crop));
        }
        key.scalar(child.filters.size());
        for (size_t filter = 0; key.complete() && filter < child.filters.size(); ++filter)
        {
            key_filter(key, child.filters[filter]);
        }
        key.scalar(child.masks.size());
        for (size_t mask = 0; mask < child.masks.size(); ++mask)
        {
            if (!key.complete() || !key_replay_range(key, *child.masks[mask], 0, child.masks[mask]->paints.size(), x, y))
            {
                return false;
            }
        }
        if (!key.complete() || !key_replay_range(key, *child.content, 0, child.content->paints.size(), x, y))
        {
            return false;
        }
    }
    return key.complete();
}


/* EN: Record the full command range of one detached layer.
 * RU: Записать весь диапазон команд независимого слоя. */
bool key_replay(PaintKey &key, const FVM_MovieRaster &job, int x, int y)
{
    return key_replay_range(key, job, 0, job.paints.size(), x, y);
}


/* EN: Select tight bounds only for leaf paints.
 * RU: Выбирать тесные границы только для конечных команд. */
bool cache_tile_paints(const FVM_MovieRaster &job)
{
    for (size_t i = 0; i < job.paints.size(); ++i)
    {
        if (job.paints[i]->group)
        {
            return false;
        }
    }
    return !job.paints.empty();
}


/* EN: Build a key for one detached layer, treating allocation failure as a cache miss.
 * RU: Собрать ключ независимого слоя и считать отказ выделения памяти промахом кэша. */
bool layer_key(const PaintGroup &group, const FilterTile &tile, int x, int y, const FVM_PathBounds &geometry,
    fvm_detail::vector<unsigned char> &bytes)
{
    if (!tile.width || !tile.height || tile.height > FVM_BITMAP_CACHE_PIXEL_BYTES / 4U / tile.width)
    {
        return false;
    }
    try
    {
        PaintKey key(bytes);
        key.scalar(tile.width);
        key.scalar(tile.height);
        const double bounds[] = {geometry.x_min, geometry.y_min, geometry.x_max, geometry.y_max};
        key.append(bounds, sizeof(bounds));
        if (group.content->paints.empty() || !key_replay(key, *group.content, x, y))
        {
            return false;
        }
        key.scalar(group.filters.size());
        for (size_t i = 0; key.complete() && i < group.filters.size(); ++i)
        {
            key_filter(key, group.filters[i]);
        }
        return key.complete();
    }
    catch (const std::bad_alloc &)
    {
        return false;
    }
}
}

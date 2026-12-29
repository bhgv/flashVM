/* Copyright (c) 2026 bhgv
 * EN: Record and replay detached display layers, blend groups and mask intervals.
 * RU: Запись и композиция отдельных слоёв, режимов смешивания и масок.
 */

namespace
{
const size_t max_layer_scratch_bytes = 96U * 1024U * 1024U; /* Temporary RGBA planes per replay. */


/* EN: Create an empty recording inheriting extent and owner admission limits.
 * RU: Создать пустую запись с размерами и лимитом памяти родительской записи. */
FVM_MovieRaster *layer(FVM_MovieRaster *owner, bool silhouette, bool isolated)
{
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    FVM_MovieRaster *result = fvm_movie_raster_create(owner->width, owner->height, transparent);
    if (result)
    {
        result->silhouette = silhouette;
        result->record_clip_spans = owner->record_clip_spans && !silhouette;
        result->isolated = isolated;
        result->budget_used = owner->budget_used;
        result->crop_count = owner->crop_count;
    }
    return result;
}


/* EN: Stage the copied effect or mask list before publishing one group command.
 * RU: Подготовить копию эффектов или масок до публикации команды группы. */
FVM_Result record_group(FVM_MovieRaster *owner, FVM_MovieRaster *const *masks, size_t count,
    unsigned blend, fvm_detail::vector<FVM_DisplayFilter> *filters, FVM_MovieRaster **out,
    FVM_RasterCache *cache = 0, bool cache_only = false)
{
    *out = 0;
    size_t bytes = sizeof(Paint) + sizeof(PaintGroup) + sizeof(FVM_MovieRaster) + count * sizeof(*masks);
    if (filters)
    {
        bytes += filters->size() * sizeof(FVM_DisplayFilter);
        for (size_t i = 0; i < filters->size(); ++i)
        {
            bytes += (*filters)[i].matrix.size() * sizeof(double) + (*filters)[i].stops.size() * sizeof(FVM_FilterStop);
            bytes += (*filters)[i].map_pixels.size();
            if ((*filters)[i].kind == FVM_FILTER_SHADER)
            {
                const FVM_DisplayFilter &shader = (*filters)[i];
                if (shader.shader_code.size() > FVM_PBJ_MAX_BYTES ||
                    shader.shader_input.size() > FVM_PBJ_FLOAT_INPUTS)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                bytes += shader.shader_code.size() + shader.shader_input.size() * sizeof(double);
                if (shader.shader_textures.size() >= 256U || bytes > max_recording_bytes ||
                    shader.shader_textures.size() > (max_recording_bytes - bytes) / sizeof(FVM_DisplayShaderTexture))
                {
                    return FVM_OUT_OF_MEMORY;
                }
                bytes += shader.shader_textures.size() * sizeof(FVM_DisplayShaderTexture);
                for (size_t texture = 0; texture < shader.shader_textures.size(); ++texture)
                {
                    const size_t cells = shader.shader_textures[texture].cells.size();
                    if (cells > (max_recording_bytes - bytes) / sizeof(float))
                    {
                        return FVM_OUT_OF_MEMORY;
                    }
                    bytes += cells * sizeof(float);
                }
            }
        }
    }
    if (bytes > max_recording_bytes - *owner->budget_used)
    {
        return FVM_OUT_OF_MEMORY;
    }
    Paint *paint = new (std::nothrow) Paint;
    if (!paint)
    {
        return FVM_OUT_OF_MEMORY;
    }
    paint->kind = Group;
    try
    {
        paint->group = new PaintGroup;
        paint->group->blend = blend;
        if (count)
        {
            paint->group->masks.assign(masks, masks + count);
        }
        const bool isolated = count || cache_only ? owner->isolated : blend == FVM_BLEND_LAYER;
        paint->group->content = layer(owner, owner->silhouette, isolated);
        if (!paint->group->content)
        {
            delete paint;
            return FVM_OUT_OF_MEMORY;
        }
        owner->paints.push_back(paint);
        if (cache)
        {
            fvm_raster_cache_retain(cache);
            paint->group->cache = cache;
            paint->group->cache_only = cache_only;
        }
        if (filters)
        {
            paint->group->filters.swap(*filters);
        }
    }
    catch (const std::bad_alloc &)
    {
        delete paint;
        return FVM_OUT_OF_MEMORY;
    }
    *owner->budget_used += bytes;
    *out = paint->group->content;
    return FVM_OK;
}
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
FVM_Result fvm_movie_raster_mask(FVM_MovieRaster *owner, FVM_MovieRaster **out, bool silhouette)
{
    *out = 0;
    if (sizeof(FVM_MovieRaster) > max_recording_bytes - *owner->budget_used)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_MovieRaster *mask = layer(owner, silhouette, false);
    if (!mask)
    {
        return FVM_OUT_OF_MEMORY;
    }
    try
    {
        owner->masks.push_back(mask);
    }
    catch (const std::bad_alloc &)
    {
        delete mask;
        return FVM_OUT_OF_MEMORY;
    }
    *owner->budget_used += sizeof(FVM_MovieRaster);
    *out = mask;
    return FVM_OK;
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
FVM_Result fvm_movie_raster_masked(FVM_MovieRaster *owner, FVM_MovieRaster *const *masks, size_t count,
    FVM_MovieRaster **out)
{
    return record_group(owner, masks, count, FVM_BLEND_NORMAL, 0, out);
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
FVM_Result fvm_movie_raster_masked_region(FVM_MovieRaster *owner, FVM_MovieRaster *mask,
    const FVM_PathBounds &bounds, FVM_MovieRaster **out)
{
    const FVM_Result result = record_group(owner, &mask, 1, FVM_BLEND_NORMAL, 0, out);
    if (result == FVM_OK)
    {
        PaintGroup &group = *owner->paints.back()->group;
        group.cropped = true;
        group.crop = bounds;
    }
    return result;
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
FVM_Result fvm_movie_raster_effect(FVM_MovieRaster *owner, unsigned blend,
    fvm_detail::vector<FVM_DisplayFilter> &filters, FVM_MovieRaster **out, FVM_RasterCache *cache, bool cache_only)
{
    if (owner->silhouette)
    {
        *out = owner;
        return FVM_OK;
    }
    return record_group(owner, 0, 0, blend, &filters, out, cache, cache_only);
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
size_t fvm_movie_raster_available(const FVM_MovieRaster *owner)
{
    return max_recording_bytes - *owner->budget_used;
}


namespace
{


/* EN: Charge simultaneous surfaces across recursive layer replay.
 * RU: Учитывать одновременно живые растры во вложенных группах. */
class GroupScratch
{
    size_t &available_; /* Remaining scratch budget for the current replay. */
    size_t used_;       /* Bytes retired when this group finishes. */

  public:
    RasterPlane content; /* Isolated layer or masked copy of the destination. */
    RasterPlane mask;    /* Intersection of authored silhouettes. */
    RasterPlane next;    /* One reusable plane when combining several masks. */


    /* EN: Prepare inactive charge while validating the requested extent.
     * RU: Подготовить учёт перед проверкой размеров временных растров. */
    explicit GroupScratch(size_t &available) : available_(available), used_(0)
    {
    }


    /* EN: Release the charge after all nested layers have returned.
     * RU: Вернуть объём после обработки вложенных слоёв. */
    ~GroupScratch()
    {
        available_ += used_;
    }


    /* EN: Reserve one to three equal-size RGBA surfaces and zero their contents.
     * RU: Выделить от одного до трёх обнулённых растров RGBA одного размера. */
    FVM_Result allocate(unsigned width, unsigned height, size_t masks)
    {
        const unsigned planes = masks > 1 ? 3 : masks ? 2 : 1;
        if (!width || !height)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (height > available_ / (planes * 4U) / width)
        {
            return FVM_OUT_OF_MEMORY;
        }
        used_ = (size_t)width * height * planes * 4U;
        available_ -= used_;
        content.allocate(width, height);
        if (masks)
        {
            mask.allocate(width, height);
            if (masks > 1)
            {
                next.allocate(width, height);
            }
        }
        return FVM_OK;
    }
};


/* EN: Intersect straight-alpha coverage and retain the first mask's RGB as scratch only.
 * RU: Пересечь покрытия по альфе. Цвет первой маски используется только как буфер. */
void intersect_mask(FVM_RasterSurface &a, const FVM_RasterSurface &b)
{
    for (unsigned row = 0; row < a.height; ++row)
    {
        unsigned char *first = a.pixels + row * a.stride + 3;
        const unsigned char *second = b.pixels + row * b.stride + 3;
        for (unsigned column = 0; column < a.width; ++column)
        {
            first[column * 4] = (unsigned char)((first[column * 4] * second[column * 4] + 127U) / 255U);
        }
    }
}


/* EN: Replace destination by its fully composed copy under partial mask coverage.
 * RU: Заменить фон его отрисованной копией с учётом неполного покрытия маски. */
void replace_masked(FVM_RasterSurface &target, const FVM_RasterSurface &changed, const FVM_RasterSurface &mask)
{
    for (unsigned row = 0; row < target.height; ++row)
    {
        unsigned char *prior = target.pixels + row * target.stride;
        const unsigned char *after = changed.pixels + row * changed.stride;
        const unsigned char *coverage = mask.pixels + row * mask.stride + 3;
        for (unsigned column = 0; column < target.width; ++column, prior += 4, after += 4, coverage += 4)
        {
            unsigned mix = *coverage;
            if (!mix)
            {
                continue;
            }
            if (mix == 255U)
            {
                std::memcpy(prior, after, 4);
                continue;
            }
            const unsigned keep = (255U - mix) * prior[3];
            const unsigned put = mix * after[3];
            const unsigned sum = keep + put;
            for (unsigned channel = 0; channel < 3; ++channel)
            {
                prior[channel] = sum ? (unsigned char)((keep * prior[channel] + put * after[channel] + sum / 2U) / sum) : 0;
            }
            prior[3] = (unsigned char)((sum + 127U) / 255U);
        }
    }
}
}


/* EN: Clamp one integer pixel boundary before narrowing it to a raster coordinate.
 * RU: Ограничить границу пикселей перед приведением к координате растра. */
static unsigned crop_pixel(double position, unsigned limit)
{
    return position <= 0 ? 0 : position >= limit ? limit : (unsigned)position;
}


#include "movie_raster_filter_region.inc"
#include "movie_raster_cache_key.inc"


/* EN: Blend the visible views of a complete source, keeping the live destination separate.
 * RU: Наложить видимые участки готового источника, сохранив собственный фон назначения. */
static void composite_tile(FVM_RasterSurface &target, const FVM_RasterSurface &content, const FilterTile &tile,
    unsigned blend, bool in_layer)
{
    const FVM_FilterRect &overlap = tile.visible;
    const unsigned width = overlap.right - overlap.left, height = overlap.bottom - overlap.top;
    FVM_RasterSurface dest = filter_view(target, overlap.left, overlap.top, width, height);
    const unsigned left = static_cast<unsigned>(static_cast<int>(overlap.left) - tile.x);
    const unsigned top = static_cast<unsigned>(static_cast<int>(overlap.top) - tile.y);
    const FVM_RasterSurface source = filter_view(content, left, top, width, height);
    fvm_display_blend(dest, source, blend, in_layer);
}


/* EN: Render an isolated effect tile and commit only after filters succeed.
 * RU: Отрисовать область эффекта отдельно и наложить её после успеха всех фильтров. */
static FVM_Result draw_effect_tile(const PaintGroup &group, FVM_RasterSurface *target, int x, int y, size_t &budget,
    bool in_layer, const FilterTile &tile, FVM_PathBounds geometry, FVM_RasterShaderPoll *poll)
{
    const int origin_x = x - tile.x, origin_y = y - tile.y;
    if (area(geometry))
    {
        offset_bounds(geometry, -static_cast<double>(tile.x), -static_cast<double>(tile.y));
    }
    fvm_detail::vector<unsigned char> key;
    const bool keyed = group.cache && layer_key(group, tile, origin_x, origin_y, geometry, key);
    if (group.cache_only && !keyed)
    {
        return FVM_NOT_FOUND;
    }
    if (keyed)
    {
        RasterPlane pixels;
        if (fvm_raster_cache_find(group.cache, key, pixels))
        {
            composite_tile(*target, pixels.surface, tile, group.blend, in_layer);
            return FVM_OK;
        }
    }

    GroupScratch scratch(budget);
    FVM_Result result = scratch.allocate(tile.width, tile.height, 0);
    FVM_RasterSurface &content = scratch.content.surface;
    if (result == FVM_OK)
    {
        result = replay(group.content, &content, origin_x, origin_y, &budget, poll);
    }
    if (result == FVM_OK)
    {
        result = fvm_display_filters(content, group.filters, budget, area(geometry) ? &geometry : 0, poll);
    }
    if (result == FVM_OK)
    {
        if (keyed)
        {
            fvm_raster_cache_store(group.cache, key, scratch.content);
        }
        composite_tile(*target, content, tile, group.blend, in_layer);
    }
    return result;
}


/* EN: Prefer a bounded tile that includes offscreen source pixels. Retry a leaf
 * filter on the visible surface if the expanded tile lacks scratch memory.
 * RU: По возможности учесть исходные пиксели вне окна. При нехватке буфера
 * повторить простой фильтр на видимой области. */
static FVM_Result draw_effect_group(const PaintGroup &group, FVM_RasterSurface *target, int x, int y, size_t &budget,
    bool in_layer, FVM_RasterShaderPoll *poll)
{
    const FilterTile viewport = {0, 0, target->width, target->height, {0, 0, target->width, target->height}};
    const FVM_PathBounds empty = {0, 0, 0, 0};
    FilterTile tile = viewport;
    FVM_PathBounds geometry = empty;
    const bool leaf = cache_tile_paints(*group.content);
    const bool tiled = effect_tile(group, *target, x, y, in_layer, budget, leaf, tile, geometry);
    if (tiled && (tile.visible.left >= tile.visible.right || tile.visible.top >= tile.visible.bottom))
    {
        return FVM_OK;
    }
    bool shader = false;
    for (size_t i = 0; i < group.filters.size(); ++i)
    {
        shader = shader || group.filters[i].kind == FVM_FILTER_SHADER;
    }
    if (shader && !tiled)
    {
        /* EN: The Shader source must not change when a work plane fails.
         * RU: Источник Shader не должен меняться при отказе рабочего растра. */
        return area(measure_paints(*group.content).coverage) ? FVM_OUT_OF_MEMORY : FVM_OK;
    }
    if (group.cache_only && !tiled)
    {
        return FVM_NOT_FOUND;
    }
    const bool outside = tile.x < 0 || tile.y < 0 || tile.width > tile.visible.right - tile.visible.left ||
        tile.height > tile.visible.bottom - tile.visible.top;
    if (shader || !outside || !leaf || group.filters.empty() || area(geometry))
    {
        return draw_effect_tile(group, target, x, y, budget, in_layer, tile, geometry, poll);
    }
    try
    {
        const FVM_Result result = draw_effect_tile(group, target, x, y, budget, in_layer, tile, geometry, poll);
        if (result != FVM_OUT_OF_MEMORY || (poll && poll->status != FVM_OK))
        {
            return result;
        }
    }
    catch (const std::bad_alloc &)
    {
        /* EN: The expanded raster is temporary. / RU: Расширенный растр временный. */
    }
    return draw_effect_tile(group, target, x, y, budget, in_layer, viewport, empty, poll);
}


/* EN: Replay a group with its real backdrop for masks or a transparent source for effects.
 * RU: Отрисовать группу с настоящим фоном для масок или пустым слоем для эффектов. */
static FVM_Result draw_group(const PaintGroup &group, FVM_RasterSurface *target, int x, int y, size_t *available,
    bool in_layer, FVM_RasterShaderPoll *poll)
{
    FVM_RasterSurface region;
    if (group.cropped)
    {
        const unsigned left = crop_pixel(std::floor(group.crop.x_min + x), target->width);
        const unsigned top = crop_pixel(std::floor(group.crop.y_min + y), target->height);
        const unsigned right = crop_pixel(std::ceil(group.crop.x_max + x), target->width);
        const unsigned bottom = crop_pixel(std::ceil(group.crop.y_max + y), target->height);
        if (right <= left || bottom <= top)
        {
            return FVM_OK;
        }
        region = *target;
        region.pixels += top * region.stride + left * 4U;
        region.width = right - left;
        region.height = bottom - top;
        target = &region;
        x -= (int)left;
        y -= (int)top;
    }
    size_t local = max_layer_scratch_bytes;
    size_t &budget = available ? *available : local;
    if (group.masks.empty())
    {
        if (!group.cache_only)
        {
            return draw_effect_group(group, target, x, y, budget, in_layer, poll);
        }
        try
        {
            if (draw_effect_group(group, target, x, y, budget, in_layer, poll) == FVM_OK)
            {
                return FVM_OK;
            }
        }
        catch (const std::bad_alloc &)
        {
            /* EN: A declined optional cache never commits partial destination pixels.
             * RU: Отказ необязательного кэша оставляет целевой растр без частичной записи. */
        }
        /* EN: Optional cache fallback cannot swallow a shader poll refusal.
         * RU: Отказ опроса шейдера нельзя скрыть обходом необязательного кэша. */
        if (poll && poll->status != FVM_OK)
        {
            return poll->status;
        }
        return replay(group.content, target, x, y, &budget, poll);
    }

    GroupScratch scratch(budget);
    FVM_Result result = scratch.allocate(target->width, target->height, group.masks.size());
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_RasterSurface &content = scratch.content.surface;
    for (unsigned row = 0; row < target->height; ++row)
    {
        std::memcpy(content.pixels + row * content.stride, target->pixels + row * target->stride,
            (size_t)target->width * 4U);
    }
    result = replay(group.content, &content, x, y, &budget, poll);
    if (result != FVM_OK)
    {
        return result;
    }
    result = replay(group.masks[0], &scratch.mask.surface, x, y, &budget, poll);
    for (size_t index = 1; result == FVM_OK && index < group.masks.size(); ++index)
    {
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        clear(&scratch.next.surface, transparent);
        result = replay(group.masks[index], &scratch.next.surface, x, y, &budget, poll);
        if (result == FVM_OK)
        {
            intersect_mask(scratch.mask.surface, scratch.next.surface);
        }
    }
    if (result == FVM_OK)
    {
        replace_masked(*target, content, scratch.mask.surface);
    }
    return result;
}

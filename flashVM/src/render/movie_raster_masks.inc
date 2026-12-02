/* Copyright (c) 2026 bhgv
 * EN: Record and composite independent SWF timeline mask groups.
 * RU: Запись и композиция независимых групп маскирования SWF.
 */

namespace
{
const size_t max_mask_raster_bytes = 96U * 1024U * 1024U; /* Temporary RGBA planes per replay. */


/* EN: Create an empty recording inheriting extent and owner admission limits.
 * RU: Создать пустую запись с размерами и лимитом памяти родительской записи. */
FVM_MovieRaster *mask_layer(FVM_MovieRaster *owner, bool silhouette)
{
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    FVM_MovieRaster *layer = fvm_movie_raster_create(owner->width, owner->height, transparent);
    if (layer)
    {
        layer->silhouette = silhouette;
        layer->budget_used = owner->budget_used;
    }
    return layer;
}
}


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
FVM_Result fvm_movie_raster_mask(FVM_MovieRaster *owner, FVM_MovieRaster **out)
{
    *out = 0;
    if (sizeof(FVM_MovieRaster) > max_recording_bytes - *owner->budget_used)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_MovieRaster *mask = mask_layer(owner, true);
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
    *out = 0;
    const size_t bytes = sizeof(Paint) + sizeof(MaskGroup) + sizeof(FVM_MovieRaster) + count * sizeof(*masks);
    if (bytes > max_recording_bytes - *owner->budget_used)
    {
        return FVM_OUT_OF_MEMORY;
    }
    Paint *paint = new (std::nothrow) Paint;
    if (!paint)
    {
        return FVM_OUT_OF_MEMORY;
    }
    paint->kind = Masked;
    try
    {
        paint->group = new MaskGroup;
        paint->group->masks.assign(masks, masks + count);
        paint->group->content = mask_layer(owner, owner->silhouette);
        if (!paint->group->content)
        {
            delete paint;
            return FVM_OUT_OF_MEMORY;
        }
        owner->paints.push_back(paint);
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


namespace
{


/* EN: Keep the two isolated surfaces charged while any nested group also draws.
 * RU: Учитывать два промежуточных растра и растры вложенных групп. */
class MaskScratch
{
    size_t &available_; /* Remaining scratch budget of the current thread's replay. */
    size_t used_;       /* Bytes charged to this pair of surfaces. */

  public:
    RasterPlane content; /* Child run on transparent pixels. */
    RasterPlane mask;    /* One reusable coverage plane for the active silhouettes. */


    /* EN: Prepare inactive charge until both requested dimensions are validated.
     * RU: Подготовить учёт до проверки размеров промежуточных растров. */
    explicit MaskScratch(size_t &available) : available_(available), used_(0)
    {
    }


    /* EN: Release the charge after nested drawing returned to its caller.
     * RU: Освободить учтённый объём после отрисовки вложенных групп. */
    ~MaskScratch()
    {
        available_ += used_;
    }


    /* EN: Allocate two transparent RGBA planes with dimensions matching the target tile.
     * RU: Выделить два прозрачных слоя RGBA по размеру целевой области. */
    FVM_Result allocate(unsigned width, unsigned height)
    {
        if (!width || !height)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (height > available_ / 8 / width)
        {
            return FVM_OUT_OF_MEMORY;
        }
        used_ = (size_t)width * height * 8;
        available_ -= used_;
        content.allocate(width, height);
        mask.allocate(width, height);
        return FVM_OK;
    }
};


/* EN: Multiply straight-alpha coverage by the shape layer and keep source RGB.
 * RU: Умножить непрямую альфу на покрытие маски, сохраняя исходный RGB. */
void apply_mask(FVM_RasterSurface &content, const FVM_RasterSurface &mask)
{
    for (unsigned int row = 0; row < content.height; ++row)
    {
        unsigned char *color = content.pixels + row * content.stride + 3;
        const unsigned char *alpha = mask.pixels + row * mask.stride + 3;
        for (unsigned int column = 0; column < content.width; ++column)
        {
            color[column * 4] = (unsigned char)((color[column * 4] * alpha[column * 4] + 127U) / 255U);
        }
    }
}
}


/* EN: Replay a child run through the intersection of its authored silhouettes.
 * No mask or child paints escape into the backdrop until the group is prepared.
 * RU: Отрисовать группу через пересечение контуров активных масок. Пиксели
 * добавляются в фон только после подготовки всей группы. */
static FVM_Result draw_masked(const MaskGroup &group, FVM_RasterSurface *target, int x, int y, size_t *available)
{
    size_t local = max_mask_raster_bytes;
    size_t &budget = available ? *available : local;
    MaskScratch scratch(budget);
    FVM_Result result = scratch.allocate(target->width, target->height);
    if (result != FVM_OK)
    {
        return result;
    }
    result = replay(group.content, &scratch.content.surface, x, y, &budget);
    for (size_t index = 0; result == FVM_OK && index < group.masks.size(); ++index)
    {
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        clear(&scratch.mask.surface, transparent);
        result = replay(group.masks[index], &scratch.mask.surface, x, y, &budget);
        if (result == FVM_OK)
        {
            apply_mask(scratch.content.surface, scratch.mask.surface);
        }
    }
    if (result == FVM_OK)
    {
        fvm_raster_over(target, &scratch.content.surface, 0, 0);
    }
    return result;
}

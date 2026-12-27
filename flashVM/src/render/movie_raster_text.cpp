/* Copyright (c) 2026 bhgv
 * EN: Paint detached TextField contours clipped to the transformed viewport.
 * RU: Отрисовка контуров TextField с отсечением по преобразованной области.
 */

#include "movie_raster.hpp"
#include "../details/vector.hpp"
#include <climits>
#include <cmath>

namespace
{
struct OwnedPath
{
    FVM_Path *path;
    /* EN: Adopt the path. / RU: Принять владение контуром. */
    explicit OwnedPath(FVM_Path *p) : path(p) {}
    /* EN: Release the path. / RU: Освободить контур. */
    ~OwnedPath() { fvm_path_destroy(path); }
};

/* EN: Write the five commands of one closed viewport rectangle into the borrowed path.
 * RU: Записать пять команд замкнутой области просмотра в заимствованный путь. */
static FVM_Result text_viewport_path(FVM_Path *path, const FVM_TextFieldScrollInfo &viewport)
{
    const double x = viewport.clip_x, y = viewport.clip_y;
    const double right = x + viewport.clip_width, bottom = y + viewport.clip_height;
    const double points[4][2] = {{x, y}, {right, y}, {right, bottom}, {x, bottom}};
    FVM_Result result = FVM_OK;
    for (unsigned int index = 0; index < 5 && result == FVM_OK; ++index)
    {
        FVM_PathCommand command = {FVM_PATH_CLOSE, {0, 0, 0}, {0, 0, 0}};
        if (index < 4)
        {
            command.verb = index ? FVM_PATH_LINE : FVM_PATH_MOVE;
            command.x[0] = points[index][0];
            command.y[0] = points[index][1];
        }
        result = fvm_path_add(path, &command);
    }
    return result;
}


}

/* EN: Paint one copied glyph path into the visible viewport tile. No script can run during compositing.
 * RU: Отрисовать контуры в видимой части области текста. Композиция не вызывает скрипт. */
FVM_Result fvm_paint_text_tile(bool antialias, unsigned long memory_limit, const FVM_Path *glyphs,
                           const FVM_Affine &world,
                           const FVM_TextFieldScrollInfo &viewport, FVM_RasterColor ink,
                           FVM_RasterSurface *surface)
{
    if (!surface || !surface->pixels || !surface->width || !surface->height || surface->width > 4096 ||
        surface->height > 4096 || surface->stride < (size_t)surface->width * 4 ||
        surface->stride > (size_t)INT_MAX / surface->height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Path *clip = 0;
    FVM_Result result = fvm_path_create(&clip);
    OwnedPath clip_owner(clip);
    FVM_PathBounds bounds;
    if (result == FVM_OK)
    {
        result = text_viewport_path(clip, viewport);
    }
    if (result == FVM_OK)
    {
        result = fvm_path_transform(clip, &world);
    }
    if (result == FVM_OK)
    {
        result = fvm_path_bounds(clip, &bounds);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const double left = bounds.x_min < 0 ? 0 : std::floor(bounds.x_min);
    const double top = bounds.y_min < 0 ? 0 : std::floor(bounds.y_min);
    const double right = bounds.x_max > surface->width ? surface->width : std::ceil(bounds.x_max);
    const double bottom = bounds.y_max > surface->height ? surface->height : std::ceil(bounds.y_max);
    if (right <= left || bottom <= top)
    {
        return FVM_OK;
    }
    FVM_RasterSurface tile = {surface->pixels + (size_t)top * surface->stride + (size_t)left * 4,
        (unsigned int)(right - left), (unsigned int)(bottom - top), surface->stride};
    FVM_Affine projection = world;
    projection.x0 -= left;
    projection.y0 -= top;
    FVM_Path *placed = 0;
    result = fvm_path_create(&placed);
    OwnedPath placed_owner(placed);
    if (result == FVM_OK)
    {
        result = fvm_path_append(placed, glyphs, &projection);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const bool pixel_aligned = !world.xy && !world.yx &&
        bounds.x_min == std::floor(bounds.x_min) && bounds.x_max == std::floor(bounds.x_max) &&
        bounds.y_min == std::floor(bounds.y_min) && bounds.y_max == std::floor(bounds.y_max);
    if (pixel_aligned)
    {
        return fvm_path_draw_quality(placed, &tile, ink, 0, 0, antialias);
    }
    /* The tile is the screen intersection. Allocate coverage only for its bounded area.
     * Временный слой занимает только часть области, пересекающую экран. */
    const size_t bytes = (size_t)tile.width * tile.height * 4;
    if (memory_limit && bytes > memory_limit / 2)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<unsigned char> pixels(bytes);
    FVM_RasterSurface layer = {pixels.begin(), tile.width, tile.height, (size_t)tile.width * 4};
    const FVM_Affine offset = {1, 0, 0, 1, -left, -top};
    result = fvm_path_transform(clip, &offset);
    if (result == FVM_OK)
    {
        result = fvm_path_draw_quality(placed, &layer, ink, 0, 0, antialias);
    }
    return result == FVM_OK ? fvm_path_mask_quality(clip, &tile, &layer, 0, antialias) : result;
}

#ifdef FVM_HAS_AGG
#include "movie_raster_text_rows.inc"
#endif

#if defined(FVM_HAS_AGG) && defined(FVM_HAS_FONTS) && defined(RENDER_JOBS)
#include "movie_raster_text_halo.inc"
#endif

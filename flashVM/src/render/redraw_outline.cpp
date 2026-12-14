/* Copyright (c) 2026 bhgv
 * EN: Outline the full viewport because FlashVM presents the whole raster.
 * RU: Обвести всю область просмотра, поскольку FlashVM выводит растр целиком.
 */
#include "redraw_outline.hpp"
#include "movie_raster.hpp"
#include "../core/runtime.hpp"

namespace
{
/* EN: Own one temporary rectangle path even if the recorder throws.
 * RU: Владеть временным прямоугольником даже при исключении из растровой записи. */
class Outline
{
    Outline(const Outline &);
    Outline &operator=(const Outline &);

  public:
    FVM_Path *path; /* Native geometry, never retained by the caller. */

    /* EN: Prepare empty ownership. / RU: Подготовить пустого владельца. */
    Outline() : path(0) {}

    /* EN: Release temporary geometry. / RU: Освободить временную геометрию. */
    ~Outline() { fvm_path_destroy(path); }
};
}


/* EN/RU: See redraw_outline.hpp. / См. redraw_outline.hpp. */
FVM_Result fvm_redraw_outline(FVM_Context &context, FVM_Object *clip, FVM_RasterSurface &surface,
                              FVM_MovieRaster *recording)
{
#if defined(GRAPHICS_AGG) || defined(GRAPHICS_CAIRO)
    if (!context.redraw_outline || clip != context.swf_root || !surface.width || !surface.height)
    {
        return FVM_OK;
    }
    const double x = surface.width - 0.5;
    const double y = surface.height - 0.5;
    const FVM_PathCommand edges[] = {
        {FVM_PATH_MOVE, {0.5, 0}, {0.5, 0}},
        {FVM_PATH_LINE, {x, 0}, {0.5, 0}},
        {FVM_PATH_LINE, {x, 0}, {y, 0}},
        {FVM_PATH_LINE, {0.5, 0}, {y, 0}},
        {FVM_PATH_CLOSE, {0, 0}, {0, 0}}
    };
    Outline border;
    FVM_Result result = fvm_path_create(&border.path);
    for (size_t i = 0; result == FVM_OK && i < sizeof(edges) / sizeof(*edges); ++i)
    {
        result = fvm_path_add(border.path, &edges[i]);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const unsigned long rgb = context.redraw_outline_rgb;
    const FVM_RasterColor color = {static_cast<unsigned char>(rgb >> 16), static_cast<unsigned char>(rgb >> 8),
        static_cast<unsigned char>(rgb), 255};
    return recording ? fvm_movie_raster_path(recording, border.path, color, 1, 0, false) :
        fvm_path_draw(border.path, &surface, color, 1, 0);
#else
    (void)context;
    (void)clip;
    (void)surface;
    (void)recording;
    return FVM_OK;
#endif
}

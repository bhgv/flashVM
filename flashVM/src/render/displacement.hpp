/* Copyright (c) 2026 bhgv
 * EN: Native displacement parameters and sampling shared by BitmapData and display layers.
 * RU: Параметры и выборка смещения для BitmapData и растровых слоёв сцены.
 */
#ifndef FVM_RENDER_DISPLACEMENT_HPP
#define FVM_RENDER_DISPLACEMENT_HPP /* Private displacement renderer. */
#include "flashvm/raster.h"

#define FVM_DISPLACEMENT_MAX_SIDE 2880U      /* Largest filtered extent in Flash Player 8. */
#define FVM_DISPLACEMENT_SCALE_MAX 65535.0   /* Largest absolute script displacement multiplier. */
#define FVM_DISPLACEMENT_INT_MIN (-2147483647L - 1L) /* Smallest signed Flash integer. */
#define FVM_DISPLACEMENT_INT_MAX 2147483647L  /* Largest signed Flash integer. */
#define FVM_DISPLACEMENT_RED 1L              /* Red channel selector. */
#define FVM_DISPLACEMENT_GREEN 2L            /* Green channel selector. */
#define FVM_DISPLACEMENT_BLUE 4L             /* Blue channel selector. */
#define FVM_DISPLACEMENT_ALPHA 8L            /* Alpha channel selector. */
#define FVM_DISPLACEMENT_MAX_RGB 0xffffffUL  /* Highest unsigned RGB property. */


/* EN: Behavior when the displaced sample leaves the source.
 * RU: Поведение при выходе смещённой выборки за границы источника. */
enum FVM_DisplacementMode
{
    FVM_DISPLACEMENT_WRAP,  /* Repeat the opposite edge. */
    FVM_DISPLACEMENT_CLAMP, /* Repeat the nearest edge pixel. */
    FVM_DISPLACEMENT_IGNORE, /* Select the corresponding original pixel. */
    FVM_DISPLACEMENT_COLOR  /* Substitute the configured RGBA color. */
};


/* EN: Copyable script parameters with no managed or raster ownership.
 * RU: Копируемые параметры скрипта без владения объектом VM или растром. */
struct FVM_Displacement
{
    long map_x;           /* Horizontal map origin relative to the source, in pixels. */
    long map_y;           /* Vertical map origin relative to the source, in pixels. */
    long component_x;     /* Script-supplied signed channel for horizontal motion. */
    long component_y;     /* Script-supplied signed channel for vertical motion. */
    double scale_x;       /* Horizontal displacement multiplier. */
    double scale_y;       /* Vertical displacement multiplier. */
    unsigned int mode;    /* FVM_DisplacementMode outside the source range. */
    FVM_RasterColor color; /* Straight replacement color used in COLOR mode. */


    /* EN: Prepare an inactive displacement. / RU: Инициализировать смещение без эффекта. */
    FVM_Displacement() : map_x(0), map_y(0), component_x(0), component_y(0), scale_x(0), scale_y(0),
        mode(FVM_DISPLACEMENT_WRAP)
    {
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        color = transparent;
    }
};

struct FVM_FilterRect; /* Half-open source sampling bounds. */


/* EN: Sample a source into a separate output buffer. start identifies the first
 * output pixel in the source coordinate system. map_origin is the map's first
 * pixel boundary in that system, and view_scale is the positive device scale.
 * The source, map and output are borrowed. An empty map preserves the source.
 * RU: Прочитать источник в независимый буфер. start задаёт первый выходной
 * пиксель в координатах источника. map_origin задаёт начало карты в той же
 * системе, view_scale — положительный масштаб. Буферы заимствуются.
 * При пустой карте источник копируется без смещения. */
void fvm_displace_pixels(const FVM_RasterSurface &source, const FVM_FilterRect &sample_bounds,
    const FVM_RasterSurface &map, const FVM_Displacement &parameters, const FVM_RasterPoint &map_origin,
    const FVM_RasterPoint &view_scale, unsigned int start_x, unsigned int start_y, FVM_RasterSurface &output);
#endif

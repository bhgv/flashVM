/* Copyright (c) 2026 bhgv
 * EN: Draw the Flash Player redraw diagnostic at the final presentation boundary.
 * RU: Рисовать границу области обновления Flash Player при выводе кадра.
 */
#ifndef FVM_REDRAW_OUTLINE_HPP
#define FVM_REDRAW_OUTLINE_HPP
#include "movie_raster.h"

/* EN: Add the owner's enabled viewport outline to surface or to a deferred recording.
 * RU: Добавить включённую границу окна в surface или в отложенную запись владельца. */
FVM_Result fvm_redraw_outline(FVM_Context &, FVM_Object *, FVM_RasterSurface &, FVM_MovieRaster *recording = 0);
#endif

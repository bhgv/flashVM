/* Copyright (c) 2026 bhgv
 * EN: Native straight-alpha RGBA compositing for retained raster layers.
 * RU: Нативное наложение растровых слоёв RGBA с непрямой альфой.
 */
#ifndef FVM_RASTER_BLIT_H
#define FVM_RASTER_BLIT_H
#include "flashvm/path.h"
#ifdef __cplusplus
extern "C" {
#endif

/* EN: Blend a validated source over a validated target with clipped integer offsets.
 * RU: Наложить проверенный источник на проверенный растр с целочисленным сдвигом. */
void fvm_raster_over(FVM_RasterSurface *dst, const FVM_RasterSurface *src, int x, int y);

#ifdef __cplusplus
}
#endif
#endif

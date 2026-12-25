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

/* EN: Scale a frozen straight-alpha layer into a clipped rectangle using nearest sampling.
 * RU: Масштабировать сохранённый слой с прямой альфой в отсечённый прямоугольник. */
void fvm_raster_over_scaled(FVM_RasterSurface *dst, const FVM_RasterSurface *src, int x, int y, int width, int height);

#ifdef __cplusplus
}

/* EN: Blend two distinct validated surfaces through a checked affine pose without vector coverage.
 * RU: Наложить два разных проверенных растера через аффинную матрицу без растеризации контура. */
FVM_Result fvm_raster_affine_over(FVM_RasterSurface &dst, const FVM_RasterSurface &src, const FVM_Affine &pose);
#endif
#endif

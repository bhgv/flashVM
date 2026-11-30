/* Copyright (c) 2026 bhgv
 * EN: Detached movie raster work for the paired FlashVM owner and raster worker.
 * RU: Независимая задача растеризации фильма для владельца FlashVM и рабочего потока.
 */
#ifndef FVM_MOVIE_RASTER_H
#define FVM_MOVIE_RASTER_H
#include "flashvm/movieclip.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_MovieRaster FVM_MovieRaster;

/* EN: Copy painter-ordered geometry and styles from the owner heap into a new job.
 * RU: Скопировать геометрию и стили из кучи владельца в порядке рисования. */
FVM_Result fvm_movie_raster_capture(FVM_Context *, FVM_Object *, const FVM_Affine *,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_MovieRaster **);

/* EN: Paint a detached job into a matching caller-owned raster. No VM access.
 * RU: Отрисовать независимую задачу в растр вызывающего. Не обращается к VM. */
FVM_Result fvm_movie_raster_draw(const FVM_MovieRaster *, FVM_RasterSurface *);

/* EN: Release the job and its captured data on either thread.
 * RU: Освободить задачу и её данные в любом из потоков. */
void fvm_movie_raster_destroy(FVM_MovieRaster *);

#ifdef __cplusplus
}
#endif
#endif

/* Copyright (c) 2026 bhgv
 * EN: Record and replay debugger-selected MovieClip subtrees without VM calls.
 * RU: Записывать и воспроизводить поддеревья MovieClip без обращения к VM.
 */
#ifndef FVM_MOVIE_RASTER_DEBUG_HPP
#define FVM_MOVIE_RASTER_DEBUG_HPP
#include "movie_raster.h"


/* EN: Capture the completed stage with numeric MovieClip paint spans.
 * RU: Записать готовую сцену с диапазонами рисования MovieClip. */
FVM_Result fvm_movie_raster_capture_debug(FVM_Context *context, FVM_Object *root, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_MovieRaster **out);

/* EN: Capture a focused subtree in parent-local coordinates, returning the mapping back to stage pixels.
 * RU: Записать поддерево в локальных координатах родителя и вернуть преобразование в пиксели сцены. */
FVM_Result fvm_movie_raster_capture_focus(FVM_Context *context, FVM_Object *clip, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_Affine &stage, FVM_MovieRaster **out);


/* EN: Enable or read scene range collection on a fresh raster recording.
 * RU: Включить или проверить сбор диапазонов в новой записи. */
void fvm_movie_raster_enable_debug(FVM_MovieRaster *job);
bool fvm_movie_raster_captures_clips(const FVM_MovieRaster *job);


/* EN: Copy id and the new paint range, from first through the current end.
 * RU: Скопировать ID и диапазон рисования от first до текущего конца. */
FVM_Result fvm_movie_raster_clip_span(FVM_MovieRaster *job, unsigned long id, size_t first);


/* EN: Replay one clip subtree after translating its screen origin by dx/dy.
 * The caller supplies pixels, dimensions and background. No VM access.
 * RU: Воспроизвести поддерево клипа со сдвигом начала dx/dy.
 * Пиксели, размеры и фон задаёт вызывающий. Без обращения к VM. */
FVM_Result fvm_movie_raster_draw_clip(const FVM_MovieRaster *job, unsigned long id, int dx, int dy,
    FVM_RasterSurface *surface, FVM_RasterColor background);

#endif

/* Copyright (c) 2027 bhgv */
#ifndef FVM_MOVIE_RASTER_MODEL_HPP
#define FVM_MOVIE_RASTER_MODEL_HPP
#include "movie_raster.hpp"


/* [GC:] EN: Consume one complete, unmodified model rectangle in a root desktop capture.
 * All inputs are borrowed by the synchronous callback only.
 * RU: Принять один целый прямоугольник модели без эффектов в корневой записи.
 * Параметры заимствуются только на время синхронного вызова. */
bool fvm_movie_raster_model(FVM_MovieRaster *, FVM_Context *, FVM_Object *, const FVM_Path *,
    const FVM_BitmapPaint &, const double *, int);
#endif

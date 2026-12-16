/* Copyright (c) 2026 bhgv
 * EN: Map a symbol's nine-slice rectangle to piecewise affine drawing regions.
 * RU: Преобразование сетки символа в участки с отдельными аффинными матрицами.
 */
#ifndef FVM_MOVIECLIP_SCALE_GRID_HPP
#define FVM_MOVIECLIP_SCALE_GRID_HPP /* Guard nine-slice rendering primitives. */
#include "../render/movie_raster.hpp"

#define FVM_SCALE_GRID_LINES 4U /* Four boundaries delimit three slices along an axis. */


/* EN: Source and destination split coordinates measured in the clip's oriented basis.
 * RU: Границы исходных и целевых участков в ориентированном базисе клипа. */
struct FVM_ScaleGridAxis
{
    double source[FVM_SCALE_GRID_LINES];      /* Local unscaled split coordinates. */
    double destination[FVM_SCALE_GRID_LINES]; /* Coordinates after resizing the middle. */
};


/* EN: Keep the two axes and the mapping from resized coordinates to the target view.
 * RU: Хранить обе оси и преобразование из нового размера в целевую проекцию. */
struct FVM_MovieScaleGrid
{
    FVM_ScaleGridAxis x;  /* Horizontal corner, side and center intervals. */
    FVM_ScaleGridAxis y;  /* Vertical corner, side and center intervals. */
    FVM_Affine oriented; /* Clip orientation and inherited viewport, without local scale. */
};


/* EN: Prepare finite slice intervals from natural bounds, center and local axis scales.
 * RU: Вычислить участки по исходной рамке, центральному прямоугольнику и масштабам осей. */
bool fvm_movie_scale_grid(const FVM_PathBounds &natural, const FVM_PathBounds &center,
    const FVM_Affine &local, const FVM_Affine &projected, FVM_MovieScaleGrid &grid);


/* EN: Build one slice matrix and clipped recording; empty slices return null.
 * RU: Построить матрицу и отсечённую запись участка. Для пустого участка вернуть null. */
FVM_Result fvm_movie_scale_slice(FVM_MovieRaster *recording, const FVM_MovieScaleGrid &grid,
    unsigned column, unsigned row, FVM_Affine &projection, FVM_MovieRaster **out);


/* EN: Convert a point in the resized grid's oriented basis back to local coordinates.
 * RU: Преобразовать точку в базисе растянутой сетки обратно в локальные координаты. */
double fvm_movie_scale_unproject(const FVM_ScaleGridAxis &axis, double coordinate);

namespace fvm_movieclip_scale_grid
{


/* [GC:] EN: Read clip's override or authored center into center. Set present
 * only for an active rectangle. Caller roots the clip and its private data.
 * RU: Прочитать сетку клипа либо символа в center. Установить present при
 * наличии прямоугольника. Вызывающий удерживает клип и его состояние. */
FVM_Result scale_grid_rect(FVM_Context *context, FVM_Object *clip, FVM_Object *data,
    FVM_PathBounds &center, bool &present);


/* [GC:] EN: Return a detached Rectangle or null in out for the native callback
 * receiver. The caller retains clip under its native barrier.
 * RU: Вернуть отдельный Rectangle либо null в out для получателя вызова.
 * Вызывающий удерживает клип под нативным барьером. */
FVM_Result scale_grid_get(FVM_Context *context, FVM_Object *clip, unsigned int, const FVM_Value *,
    FVM_Value *out, void *);


/* [GC:] EN: Copy the four finite coordinates from one argument into clip's
 * private grid. Null suppresses an authored grid. Success sets out to
 * undefined and requests a redraw. Caller retains clip and args.
 * RU: Скопировать четыре конечных координаты из одного аргумента в сетку
 * клипа. Null отключает авторскую сетку. При успехе записать undefined в
 * out и запросить перерисовку. Вызывающий удерживает clip и args. */
FVM_Result scale_grid_set(FVM_Context *context, FVM_Object *clip, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *);
}
#endif

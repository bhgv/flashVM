/* FlashVM: traced live BitmapData fills for MovieClip drawing and portable bitmap sampling. */
#ifndef FVM_BITMAP_FILL_HPP
#define FVM_BITMAP_FILL_HPP /* Include guard for managed bitmap fill bridges. */
#include "../core/runtime.hpp"
#include "../render/stroke_caps.hpp"
#include "../render/movie_raster.h"
#include "flashvm/bitmap_paint.h"
#include "flashvm/projective_paint.h"
#include "movieclip_mesh.hpp"


/* [GC:] Capture a live bitmap and copied matrix in an atomically published drawing descriptor. */
FVM_Result fvm_movieclip_bitmap_begin(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);

/* [GC:] EN: Publish a copied native bitmap style to prepared drawing state,
 * retaining the live bitmap. A null image ends the fill. No script runs.
 * RU: Опубликовать копию стиля bitmap в подготовленное состояние рисования,
 * удерживая живой bitmap. Null завершает заливку. Скрипт не выполняется. */
FVM_Result fvm_movieclip_bitmap_style(FVM_Context *context, FVM_Object *data,
    FVM_Object *image, const FVM_Affine &matrix, bool repeat, bool smoothing, bool stroke = false);


/* [GC:] Resolve retained bitmap pixels under the caller's native barrier and paint their current
 * contents. */
FVM_Result fvm_movieclip_bitmap_draw(FVM_Context *,
                                     FVM_Object *,
                                     const FVM_Affine &,
                                     const FVM_Path *,
                                     FVM_RasterSurface *,
                                     const double *,
                                     const double *,
                                     int,
                                     double stroke_width = 0,
                                     FVM_StrokeCaps cap = FVM_STROKE_CAP_ROUND,
                                     unsigned join = FVM_STROKE_JOIN_ROUND, FVM_MovieRaster *recording = 0,
                                     double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT,
                                     const FVM_ProjectivePaintMap *projection = 0, bool outline_stroke = false);

/* [GC:] EN: Paint explicit UV/UVT using retained live bitmap sampling options.
 * RU: Рисовать явные UV/UVT с сохранёнными параметрами живой bitmap. */
FVM_Result fvm_movieclip_bitmap_draw_mesh(FVM_Context *context, FVM_Object *part,
    const FVM_GraphicsMesh *mesh, FVM_RasterSurface *destination,
    const double *multiply_values, const double *add, FVM_MovieRaster *recording);
#endif

/* FlashVM: transactional BitmapData drawing from live pixels or normalized MovieClip subtrees. */
#ifndef FVM_BITMAP_DRAW_HPP
#define FVM_BITMAP_DRAW_HPP /* Include guard for bitmap drawing integration. */
#include "../core/runtime.hpp"
#include "flashvm/bitmap_paint.h"


/* [GC:] Draw a protected bitmap/clip into temporary pixels before publishing the blended result. */
FVM_Result fvm_bitmap_draw(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Draw into target using the AVM2 source rules. The rooted args
 * supply source, matrix, color, blend, clipping and smoothing in AS3 order.
 * RU: Рисовать в target по правилам источников AVM2. Удерживаемые args
 * задают источник, матрицу, цвет, смешивание, обрезку и сглаживание в порядке AS3. */
FVM_Result fvm_bitmap_draw_avm2(FVM_Context *context, FVM_Object *target, unsigned count,
    const FVM_Value *args, FVM_Value *out, FVM_Object *caller);


/* [GC:] EN: Draw two live rooted bitmaps owned by one context. Supply
 * checked affine, color and clip arrays of 6, 8 and 4 doubles respectively.
 * A null blend means normal. The owner thread publishes the complete image.
 * RU: Рисовать между удерживаемыми растрами одного контекста. Передать
 * проверенные матрицу, цвет и область из 6, 8 и 4 чисел. Без blend режим
 * normal. Поток владельца публикует готовое изображение целиком. */
FVM_Result fvm_bitmap_draw_values(FVM_Object &target, FVM_Object &source,
    const double *matrix, const double *color, const FVM_Value *blend,
    const double *clip, bool smoothing);


/* [GC:] Render a retained clip subtree with an explicit root matrix/color and preserved child
 * poses; optional caller-owned coverage receives geometry independent of source alpha.
 * EN: spatial_children enables the AVM2 source-local projection path;
 * RU: spatial_children включает проекцию потомков AVM2 в базисе источника.  */
FVM_Result fvm_movieclip_render_bitmap(FVM_Context *,
                                       FVM_Object *,
                                       FVM_RasterSurface *,
                                       const FVM_Affine &,
                                       const double *,
                                       const double *,
                                       FVM_RasterSurface *coverage = 0, bool spatial_children = false);
#endif

/* Copyright (c) 2026 bhgv
 * EN: Refresh native morph geometry after an authored ratio change.
 * RU: Обновление геометрии морфинга после изменения Ratio.
 */
#ifndef FVM_MOVIECLIP_MORPH_HPP
#define FVM_MOVIECLIP_MORPH_HPP /* Guard morph scene integration. */
#include "flashvm/flashvm.h"


/* [GC:] EN: Publish interpolated paths owned by this instance.
 * RU: Опубликовать интерполированные контуры этого экземпляра. */
FVM_Result fvm_movieclip_update_morph(FVM_Context *context, FVM_Object *state);
#endif

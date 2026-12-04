/* Copyright (c) 2026 bhgv
 * EN: Keep normalized script filters as portable scene state.
 * RU: Хранение нормализованных фильтров скрипта в переносимом состоянии сцены.
 */
#ifndef FVM_CLIP_FILTER_STATE_HPP
#define FVM_CLIP_FILTER_STATE_HPP /* Guard private display filter snapshots. */
#include "../render/display_effects.hpp"
#include "flashvm/value.h"


/* [GC:] EN: Copy values into a private managed Array in context and publish it in out on success.
 * RU: Скопировать значения в закрытый массив контекста и вернуть его в out при успехе. */
FVM_Result fvm_clip_filter_store(FVM_Context *context, const fvm_detail::vector<FVM_DisplayFilter> &values,
    FVM_Object *const *maps, FVM_Value &out);


/* EN: Decode the owner thread's private Array into independent native values.
 * The caller discards the output on malformed state or allocation failure.
 * RU: Прочитать закрытый массив потока-владельца в отдельные нативные значения.
 * При повреждённых данных или отказе памяти вызывающий отбрасывает результат. */
FVM_Result fvm_clip_filter_restore(FVM_Object *array, fvm_detail::vector<FVM_DisplayFilter> &out, FVM_Object **maps);
#endif

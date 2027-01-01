/* Copyright (c) 2027 bhgv
 * EN: Shared masked comparison for ActionScript and FRE.
 * RU: Общее сравнение по маске для ActionScript и FRE. */
#ifndef FVM_BITMAP_THRESHOLD_HPP
#define FVM_BITMAP_THRESHOLD_HPP
#include "bitmap_region.hpp"


/* EN: Decode the exact counted operator string. Six denotes an unsupported operator.
 * RU: Разобрать операцию по строке с длиной. Шесть означает неизвестную операцию. */
unsigned fvm_bitmap_threshold_operator(const FVM_Value &operation);


/* [GC:] EN: Compare masked ARGB after validation and clipping. Reverse overlapping
 * self-copies as needed. Return matched pixels without allocation or guest calls.
 * RU: Сравнить ARGB по маске после проверки и отсечения. При наложении областей
 * обходить в обратном порядке. Вернуть число совпадений без выделения памяти и вызовов гостя. */
unsigned fvm_bitmap_threshold_pixels(FVM_BitmapState &target, const FVM_BitmapState &input,
    const FVM_BitmapRegion &region, unsigned comparison, unsigned long threshold,
    unsigned long replacement, unsigned long mask, bool copy);
#endif

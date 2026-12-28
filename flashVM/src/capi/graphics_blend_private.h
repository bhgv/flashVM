/* Copyright (c) 2026 bhgv
 * EN/RU: Reference blend helpers / вспомогательные операции смешивания.
 */
#ifndef FLASHVM_GRAPHICS_BLEND_PRIVATE_H
#define FLASHVM_GRAPHICS_BLEND_PRIVATE_H
#include "flashvm/graphics_blend.h"

void fvm_graphics_blend_reset(FVM_GraphicsBlendFactorsState *state);

/* EN: Calculate normalized output from an unmodified source/destination snapshot.
 * RU: Вычислить нормированный результат из неизменённых src/dst.
 */
void fvm_graphics_blend_apply(const FVM_GraphicsBlendFactorsState *state,
    double *color, const unsigned char *destination);

#endif

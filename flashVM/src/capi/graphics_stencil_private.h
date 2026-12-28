/* Copyright (c) 2026 bhgv
 * EN/RU: Common reference state / общее эталонное состояние.
 */
#ifndef FLASHVM_GRAPHICS_STENCIL_PRIVATE_H
#define FLASHVM_GRAPHICS_STENCIL_PRIVATE_H
#include "flashvm/graphics_stencil.h"

typedef struct FvmStencilFace
{
    FVM_GraphicsCompare compare;
    FVM_GraphicsStencilAction pass;
    FVM_GraphicsStencilAction depth_fail;
    FVM_GraphicsStencilAction stencil_fail;
} FvmStencilFace;

typedef struct FvmStencilState
{
    int enabled;                /* Explicit actions configured / Правила заданы. */
    unsigned int reference;
    unsigned int read_mask;
    unsigned int write_mask;
    FvmStencilFace front;
    FvmStencilFace back;
} FvmStencilState;

/* EN/RU: Reset default rules / сброс правил. */
void fvm_graphics_stencil_reset(FvmStencilState *state);

/* EN/RU: Compare masked stencil / сравнить masked stencil. */
int fvm_graphics_stencil_pass(const FvmStencilState *state, const FvmStencilFace *face,
    unsigned int stored);

/* EN/RU: Apply one action and write mask / применить действие и маску записи. */
unsigned char fvm_graphics_stencil_apply(const FvmStencilState *state,
    FVM_GraphicsStencilAction action, unsigned char stored);

#endif

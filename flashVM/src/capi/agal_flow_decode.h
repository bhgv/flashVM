/* Copyright (c) 2026 bhgv
 * EN: Bounded definite-assignment state of structured AGAL2 blocks.
 * RU: Ограниченное состояние гарантированных записей блоков AGAL2.
 */
#ifndef FLASHVM_AGAL_FLOW_DECODE_H
#define FLASHVM_AGAL_FLOW_DECODE_H
#include "agal_private.h"

#define AGAL_FLOW_MAX_DEPTH 16U /* Local validation budget / Локальный бюджет. */

typedef struct AgalFlowFrame
{
    unsigned char temps[AGAL_TEMPS]; /* Incoming or then-arm masks / Вход или then. */
    unsigned char writes[FVM_GRAPHICS_AGAL2_VARYINGS]; /* Varying masks / Маски v. */
    unsigned long output; /* Output mask / Маска выхода. */
    unsigned int branch; /* Unresolved forward jump / Незакрытый переход. */
    int has_else; /* Else already seen / Уже был else. */
} AgalFlowFrame;

typedef struct AgalFlowCheck
{
    AgalFlowFrame frames[AGAL_FLOW_MAX_DEPTH]; /* Lexical block stack / Стек блоков. */
    unsigned int depth; /* Active nesting / Глубина. */
    int mip_texture; /* Declared mip sampling seen / Была mip-выборка. */
} AgalFlowCheck;

/* EN: Update definite masks and resolve forward targets. Never admits
 * mixed mip sampling and flow in one stage until divergent helper evaluation exists.
 * RU: Обновить гарантированные маски и цели. Не допускает смешивания
 * mip-выборок и ветвлений в одной стадии до поддержки расхождения соседей. */
FVM_Result fvm_agal_flow_step(AgalFlowCheck *check, AgalPlan *plan,
    unsigned int index, unsigned char *temps, unsigned long *output);

#endif

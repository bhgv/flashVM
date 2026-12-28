/* Copyright (c) 2026 bhgv
 * EN: Private stencil arithmetic and reset hooks for common D24S8.
 * RU: Закрытая арифметика stencil и сброс общей D24S8.
 */
#ifndef FLASHVM_GRAPHICS_STENCIL_PRIVATE_H
#define FLASHVM_GRAPHICS_STENCIL_PRIVATE_H
#include "flashvm/graphics_stencil.h"

#define FVM_DRAW_STENCIL_OFFSET 3U /* Byte after little-endian D24 / Байт после D24. */


/* EN: Reset an owned state to default comparison/actions and masks.
 * RU: Сбросить состояние владельца к исходным сравнению/операциям и маскам. */
void fvm_draw_stencil_reset(FVM_GraphicsStencilState *state);


/* EN: Nonzero when this face needs a stencil test or update.
 * RU: Неноль, когда грани нужна проверка или обновление S8. */
int fvm_draw_stencil_active(const FVM_GraphicsStencilFaceState *face);


/* EN: Compare masked eight-bit reference against masked stored value.
 * RU: Сравнить маскированное восьмибитное reference с сохранённым. */
int fvm_draw_stencil_compare(const FVM_GraphicsStencilState *state,
    FVM_GraphicsCompare compare, unsigned char stored);


/* EN: Apply an admitted operation, combining only write-mask bits with old S8.
 * RU: Применить допущенную операцию, заменяя только биты write-mask. */
void fvm_draw_stencil_update(const FVM_GraphicsStencilState *state,
    FVM_GraphicsStencilAction action, unsigned char *stored);
#endif

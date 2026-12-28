/* Copyright (c) 2026 bhgv
 * EN: Common reference stencil controls without extending provider ABI v1.
 * RU: Общие эталонные настройки stencil без расширения ABI провайдера v1.
 */
#ifndef FLASHVM_GRAPHICS_STENCIL_H
#define FLASHVM_GRAPHICS_STENCIL_H
#include "graphics_depth.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum FVM_GraphicsStencilAction
{
    FVM_GRAPHICS_STENCIL_KEEP = 0,               /* Unchanged / Не менять. */
    FVM_GRAPHICS_STENCIL_ZERO = 1,               /* Zero / Ноль. */
    FVM_GRAPHICS_STENCIL_SET = 2,                /* Reference / Эталон. */
    FVM_GRAPHICS_STENCIL_INVERT = 3,             /* Bitwise not / Инверсия. */
    FVM_GRAPHICS_STENCIL_INCREMENT_SATURATE = 4, /* Clamp at 255 / Насыщение. */
    FVM_GRAPHICS_STENCIL_DECREMENT_SATURATE = 5, /* Clamp at 0 / Насыщение. */
    FVM_GRAPHICS_STENCIL_INCREMENT_WRAP = 6,     /* Modulo 256 / По модулю. */
    FVM_GRAPHICS_STENCIL_DECREMENT_WRAP = 7      /* Modulo 256 / По модулю. */
} FVM_GraphicsStencilAction;


/* EN: Configure front/back/both face rules on a live D24S8 reference surface.
 * NONE is not a face selection here. Comparison uses masked reference as
 * incoming and masked stored stencil as destination. Actions select pass,
 * depth failure or stencil failure (which takes precedence). Discard changes
 * nothing. Successful surface configure resets both faces to ALWAYS/KEEP.
 * RU: Настроить правила лицевых/обратных/обеих граней на живой D24S8.
 * NONE здесь не выбор граней. Сравнение masked reference с masked stencil.
 * Действия при успехе, отказе depth или отказе stencil (приоритет).
 * Discard ничего не меняет. Настройка поверхности сбрасывает ALWAYS/KEEP.
 */
FVM_API FVM_Result fvm_graphics_device_set_stencil_actions(FVM_GraphicsDevice *device,
    FVM_GraphicsCull faces, FVM_GraphicsCompare compare, FVM_GraphicsStencilAction pass,
    FVM_GraphicsStencilAction depth_fail, FVM_GraphicsStencilAction stencil_fail);


/* EN: Snapshot shared unsigned 8-bit reference/read/write mask. No action
 * is performed until draw. Values above 255 reject; clear ignores write mask.
 * RU: Скопировать общие 8-битные reference/read/write mask. До draw действия
 * нет. Значения выше 255 отклоняются; clear не учитывает write mask.
 */
FVM_API FVM_Result fvm_graphics_device_set_stencil_reference(FVM_GraphicsDevice *device,
    unsigned int reference, unsigned int read_mask, unsigned int write_mask);

#ifdef __cplusplus
}
#endif
#endif

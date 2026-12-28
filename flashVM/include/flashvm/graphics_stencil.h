/* Copyright (c) 2026 bhgv
 * EN: Shared S8 reference operations, separate from the provider pipeline ABI.
 * RU: Общие операции S8 эталона отдельно от ABI pipeline провайдера.
 */
#ifndef FLASHVM_GRAPHICS_STENCIL_H
#define FLASHVM_GRAPHICS_STENCIL_H
#include "graphics_depth.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_STENCIL_MASK 255U /* Eight bits / Восемь бит. */


/* EN: Closed stencil update operations on one unsigned byte.
 * RU: Закрытые операции обновления одного беззнакового байта. */
typedef enum FVM_GraphicsStencilAction
{
    FVM_GRAPHICS_STENCIL_KEEP = 0, /* No update / Без изменения. */
    FVM_GRAPHICS_STENCIL_ZERO = 1, /* Zero / Ноль. */
    FVM_GRAPHICS_STENCIL_SET = 2, /* Reference / Значение сравнения. */
    FVM_GRAPHICS_STENCIL_INVERT = 3, /* Bitwise complement / Инверсия битов. */
    FVM_GRAPHICS_STENCIL_INCREMENT_SATURATE = 4, /* Clamp at 255 / Насыщение. */
    FVM_GRAPHICS_STENCIL_DECREMENT_SATURATE = 5, /* Clamp at 0 / Насыщение. */
    FVM_GRAPHICS_STENCIL_INCREMENT_WRAP = 6, /* Modulo 256 / По модулю. */
    FVM_GRAPHICS_STENCIL_DECREMENT_WRAP = 7 /* Modulo 256 / По модулю. */
} FVM_GraphicsStencilAction;


/* EN: Depth comparison has priority over stencil comparison.
 * RU: Сравнение глубины выполняется перед сравнением stencil. */
typedef struct FVM_GraphicsStencilFaceState
{
    FVM_GraphicsCompare compare; /* Masked reference OP masked stored / Сравнение. */
    FVM_GraphicsStencilAction both_pass; /* Depth and stencil pass / Оба прошли. */
    FVM_GraphicsStencilAction depth_fail; /* Depth fails / Не прошла глубина. */
    FVM_GraphicsStencilAction stencil_fail; /* Depth passes; stencil fails / Не прошёл S8. */
} FVM_GraphicsStencilFaceState;


/* EN: Owner-local copy; no native handles or provider state pointers.
 * RU: Копия владельца; без нативных токенов и указателей провайдера. */
typedef struct FVM_GraphicsStencilState
{
    size_t struct_size; /* Exact sizeof / Точный размер. */
    unsigned int reference; /* Low 8 bits / Младшие 8 бит. */
    unsigned int read_mask; /* Low 8 bits / Младшие 8 бит. */
    unsigned int write_mask; /* Low 8 bits / Младшие 8 бит. */
    FVM_GraphicsStencilFaceState front; /* Clockwise reference face / Лицевая. */
    FVM_GraphicsStencilFaceState back; /* Counterclockwise / Обратная. */
} FVM_GraphicsStencilState;


/* EN: Set comparison and three actions for the selected faces. NONE selects
 * neither face (valid no-op). Device must be live with common D24S8.
 * Default per face: ALWAYS/KEEP/KEEP/KEEP. No provider callback or draw.
 * RU: Установить сравнение и три операции выбранных граней. NONE не выбирает
 * ни одной грани (без изменений). Нужно живое устройство с общей D24S8.
 * По умолчанию ALWAYS/KEEP/KEEP/KEEP. Без callback и рисования. */
FVM_API FVM_Result fvm_graphics_device_set_stencil_actions(FVM_GraphicsDevice *device,
    FVM_GraphicsCull faces, FVM_GraphicsCompare compare, FVM_GraphicsStencilAction both_pass,
    FVM_GraphicsStencilAction depth_fail, FVM_GraphicsStencilAction stencil_fail);


/* EN: Keep the low eight bits of reference and both masks. Default 0,255,255.
 * No drawing; live common D24S8 required. Errors retain previous state.
 * RU: Сохранить младшие восемь бит reference и обеих масок. Defaults 0,255,255.
 * Без рисования; нужна живая общая D24S8. При отказе прежнее состояние. */
FVM_API FVM_Result fvm_graphics_device_set_stencil_reference(FVM_GraphicsDevice *device,
    unsigned int reference, unsigned int read_mask, unsigned int write_mask);


/* EN: Copy current accepted state into exact-size out; errors leave it intact.
 * State resets on successful configure and context loss. Owner thread only.
 * RU: Копировать текущее состояние в out точного размера; при отказе неизменно.
 * Состояние сбрасывается при успешном configure и потере контекста. Поток владельца. */
FVM_API FVM_Result fvm_graphics_device_get_stencil(const FVM_GraphicsDevice *device,
    FVM_GraphicsStencilState *out);

#ifdef __cplusplus
}
#endif
#endif

/* Copyright (c) 2026 bhgv
 * EN: One-shot reference texture draw with a caller-owned D24S8 attachment.
 * RU: Разовое эталонное рисование в текстуру с D24S8 вызывающего.
 */
#ifndef FLASHVM_GRAPHICS_RENDER_TEXTURE_DEPTH_H
#define FLASHVM_GRAPHICS_RENDER_TEXTURE_DEPTH_H
#include "graphics_stencil.h"

#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Same target, geometry, optional pipeline and work contracts as
 * fvm_graphics_device_draw_triangles_to_texture, but depth test/write and
 * the optional explicit two-sided stencil state are admitted. Supply a
 * writable initialized D24S8 array (exactly width*height*4 bytes for the
 * selected mip, top row first, LE D24 followed by S8). Null stencil selects
 * ALWAYS/KEEP/default masks. Caller owns the attachment across calls;
 * no allocation is retained by the device. Do not alias other parameters
 * or mutate attachment from callbacks. A draw commits the complete texture
 * first, then copies scratch depth/stencil; every failure preserves both.
 * Zero triangles still validates attachment and state; no provider calls.
 * No backbuffer or present required; no implicit clear.
 * RU: Те же цель, геометрия, необязательный pipeline и учёт работы, что
 * в fvm_graphics_device_draw_triangles_to_texture, но разрешены depth
 * test/write и необязательное явное двустороннее состояние stencil.
 * Передать инициализированную доступную для записи D24S8 (ровно
 * width*height*4 байт выбранного mip, строки сверху, LE D24 затем S8).
 * Null stencil — ALWAYS/KEEP/обычные маски. Вызывающий владеет D24S8 между
 * вызовами; устройство не удерживает выделений. Не совмещать с другими
 * параметрами и не менять из callback. Сначала публикуется вся текстура,
 * затем scratch D24S8; любой отказ сохраняет обе. Ноль треугольников
 * проверяет D24S8 и состояние без callback. Без backbuffer, present и clear. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_to_texture_depth(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, const FVM_GraphicsStencilState *stencil,
    void *depth, size_t depth_bytes, FVM_GraphicsDrawWork work, void *work_state);

#ifdef __cplusplus
}
#endif
#endif

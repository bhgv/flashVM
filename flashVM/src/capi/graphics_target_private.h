/* Copyright (c) 2026 bhgv
 * EN: Shared active-target access for reference clear, pipeline and raster.
 * RU: Общий доступ к активной поверхности для clear, pipeline и raster.
 */
#ifndef FVM_GRAPHICS_TARGET_PRIVATE_H
#define FVM_GRAPHICS_TARGET_PRIVATE_H
#include "graphics_device_internal.h"

/* EN: Active scope dimensions, not necessarily backbuffer dimensions.
 * RU: Размеры активной области, не обязательно backbuffer. */
void fvm_graphics_target_size(const FVM_GraphicsDevice *device, unsigned int *width,
    unsigned int *height);

/* EN: Borrow active D24S8 bytes, zero size when absent; owner only.
 * RU: Заимствовать активную D24S8, нулевой размер при отсутствии. */
unsigned char *fvm_graphics_target_depth(const FVM_GraphicsDevice *device, size_t *bytes);

/* EN: Borrow active stencil state; owner only, no callback.
 * RU: Заимствовать активное состояние stencil; только владелец, без callback. */
FVM_GraphicsStencilState *fvm_graphics_target_stencil(FVM_GraphicsDevice *device);

/* EN: Release temporary D24S8 and restore unchanged backbuffer scope.
 * RU: Освободить временную D24S8, вернуть неизменную область back. */
void fvm_graphics_target_drop(FVM_GraphicsDevice *device);

/* EN: Read or atomically replace the complete active RGBA8 face/backbuffer.
 * Caller checks readiness and capacity; provider contract is synchronous.
 * RU: Прочитать или атомарно заменить всю активную RGBA8 грань/backbuffer.
 * Готовность и размер проверяет вызывающий; синхронный договор провайдера. */
FVM_Result fvm_graphics_target_read(FVM_GraphicsDevice *device, void *out, size_t bytes);
FVM_Result fvm_graphics_target_replace(FVM_GraphicsDevice *device, const void *data, size_t bytes);

/* EN: Clear only the selected texture, caller checks live target.
 * RU: Очистить выбранную текстуру; вызывающий проверяет живую область. */
FVM_Result fvm_graphics_target_clear(FVM_GraphicsDevice *device, FVM_RasterColor color);

#endif

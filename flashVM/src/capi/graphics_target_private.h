/* Copyright (c) 2026 bhgv
 * EN: Shared active-target access for reference clear, pipeline and raster.
 * RU: Общий доступ к активной поверхности для clear, pipeline и raster.
 */
#ifndef FVM_GRAPHICS_TARGET_PRIVATE_H
#define FVM_GRAPHICS_TARGET_PRIVATE_H
#include "graphics_device_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Select mip zero. With preserve_depth, transfer compatible D24S8
 * between consecutive texture scopes after successful validation only.
 * Owner thread, no callbacks. Failure leaves all attachments intact.
 * RU: Выбор mip 0. При preserve_depth передать совместимую D24S8 соседней
 * цели только после проверок. Поток владельца, без callback. Отказ
 * сохраняет все прежние вложения. */
FVM_Result fvm_graphics_target_select(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int samples,
    int with_depth, int preserve_depth);


/* EN: Add or replace oc1..3 in a live CPU scope at mip zero. Require a
 * distinct texture, equal dimensions, sample count and depth choice.
 * The old slot is preserved on failure. No callbacks, owner thread.
 * RU: Добавить или заменить oc1..3 в активной области CPU на mip 0.
 * Нужна другая текстура того же размера, числа проб и режима глубины.
 * При отказе прежний слот сохранён. Без callback, поток владельца. */
FVM_Result fvm_graphics_target_attach_color(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle texture, unsigned int face,
    unsigned int samples, int depth);


/* EN: Invalidate stored samples for an uploaded base face or all faces.
 * RU: Пометить пробы устаревшими при загрузке грани или всех граней. */
void fvm_graphics_target_uploaded(FVM_GraphicsDevice *device, unsigned long token,
    unsigned int face, int all_faces);


/* EN: Return nonzero for any active output with this token.
 * RU: Вернуть неноль для активного выхода с таким токеном. */
int fvm_graphics_target_contains(const FVM_GraphicsDevice *device, unsigned long token);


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

/* EN: Release temporary color and D24S8, restore unchanged backbuffer scope.
 * RU: Освободить временные цвет и D24S8, вернуть неизменную область back. */
void fvm_graphics_target_drop(FVM_GraphicsDevice *device);

/* EN: Clear only the selected texture, caller checks live target.
 * RU: Очистить выбранную текстуру; вызывающий проверяет живую область. */
FVM_Result fvm_graphics_target_clear(FVM_GraphicsDevice *device, FVM_RasterColor color);

#ifdef __cplusplus
}
#endif
#endif

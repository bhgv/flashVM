/* Copyright (c) 2026 bhgv
 * EN: Private optional draw accelerator. Storage and presentation remain common.
 * RU: Внутренний ускоритель рисования с общим хранением и показом.
 */
#ifndef FVM_GRAPHICS_ACCELERATION_H
#define FVM_GRAPHICS_ACCELERATION_H
#include "graphics_draw_private.h"

#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Read private preview counters for the current EGL generation without touching GL.
 * RU: Получить счётчики просмотра текущего поколения EGL без обращения к GL. */
void fvm_graphics_skin_stats(const FVM_GraphicsDevice *device, size_t *draws, size_t *uploads);


/* EN: Select a renderer without retiring buffers. A missing driver leaves CPU usable.
 * RU: Сменить рендерер с сохранением буферов. Без драйвера работает CPU. */
void fvm_graphics_accelerate(FVM_GraphicsDevice *device, int policy);


/* EN: Retire any accelerator before losing device storage. Idempotent.
 * RU: Удалить ускоритель до потери ресурсов устройства. Допустим повтор. */
void fvm_graphics_accelerator_drop(FVM_GraphicsDevice *device);


/* EN: Try one validated batch with bounded sample count. False leaves scratch unchanged.
 * RU: Попытаться вывести проверенный пакет с ограничением проб. При отказе копии неизменны. */
int fvm_graphics_accelerator_draw(FvmDrawTarget *target, FVM_GraphicsHandle indices,
    size_t first, size_t count);

/* EN/RU: Prepare before replacing a live accelerator / Подготовить до замены. */
FVM_Result fvm_graphics_accelerator_switch(FVM_GraphicsDevice *device, int policy);

#ifdef __cplusplus
}
#endif
#endif

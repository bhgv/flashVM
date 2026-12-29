/* Copyright (c) 2026 bhgv
 * EN: Private, owner-thread two-phase CPU backbuffer replacement.
 * RU: Закрытая двухфазная замена буфера CPU на потоке владельца.
 */
#ifndef FVM_GRAPHICS_SURFACE_PENDING_H
#define FVM_GRAPHICS_SURFACE_PENDING_H
#include "flashvm/graphics_device.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_PendingSurface
{
    FVM_GraphicsDevice *device; /* Borrowed until commit / Заимствован до публикации. */
    void *state;                /* Unpublished CPU pair / Новая пара CPU. */
    unsigned char *depth;       /* Optional D24S8 / Необязательный D24S8. */
    unsigned char *colors;      /* Optional sample storage / Хранилище выборок. */
    unsigned long depth_bytes;  /* D24S8 cost / Объём D24S8. */
    unsigned long sample_bytes; /* Color sample cost / Объём выборок. */
    unsigned long surface_bytes; /* Back and front / Обе поверхности. */
    unsigned long used_bytes;   /* Post-commit total / Итоговый расход. */
    unsigned int width;         /* Physical pixels / Физические пиксели. */
    unsigned int height;        /* Physical pixels / Физические пиксели. */
    unsigned int samples;       /* Samples per pixel / Выборок на пиксель. */
} FVM_PendingSurface;

/* EN: Prepare each CPU device once. Between prepare and commit/cancel there
 * may be no user callbacks or other mutations. Failure retains no storage.
 * RU: Подготовить каждое устройство CPU один раз. До публикации/отмены нет
 * внешних вызовов и других изменений. При ошибке память не удерживается. */
FVM_Result fvm_graphics_surface_prepare(FVM_GraphicsDevice *device, unsigned int width,
    unsigned int height, unsigned int samples, int depth, FVM_PendingSurface *pending);

/* EN: Consume one successfully prepared replacement without allocation.
 * RU: Применить или освободить подготовленную замену без выделения памяти. */
void fvm_graphics_surface_commit(FVM_PendingSurface *pending);
void fvm_graphics_surface_cancel(FVM_PendingSurface *pending);

/* EN: Allocate isolated CPU state, leaving the old pair untouched.
 * RU: Выделить независимое состояние CPU, сохранив прежнюю пару. */
FVM_Result fvm_graphics_cpu_replacement(FVM_PendingSurface *pending);

#ifdef __cplusplus
}
#endif
#endif

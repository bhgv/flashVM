/* Copyright (c) 2026 bhgv
 * EN: Expose the common detached MovieClip view to a C playback owner.
 * RU: Предоставлять общую копию вида MovieClip владельцу плеера на C.
 */
#ifndef FVM_ATTACHED_SCENE_H
#define FVM_ATTACHED_SCENE_H
#include "flashvm/value.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_AttachedScene FVM_AttachedScene; /* Owner-local tree and raster. */

/* EN: Release the copied scene and clear the caller's slot.
 * RU: Освободить снимок сцены и очистить слот владельца. */
void fvm_attached_scene_clear(FVM_AttachedScene **);

/* EN: Capture after a completed tick; borrow the VM only on its owner thread.
 * Return 1 when a copied scene is ready for publication, otherwise 0.
 * RU: Записать снимок после такта, заимствуя VM только в её потоке.
 * Вернуть 1 при готовности копии к публикации, иначе 0. */
int fvm_attached_scene_capture(FVM_AttachedScene **, FVM_Context *, FVM_Object *);

/* EN: Copy raw topology at a stop and retain the last completed paint.
 * RU: Скопировать топологию на остановке и сохранить последнюю запись рисования. */
void fvm_attached_scene_stop(FVM_AttachedScene **, FVM_Context *, FVM_Object *);

/* EN: Apply a counted selection, focus or paused hit test without entering AVM1.
 * RU: Применить команду выделения, перехода или проверки пикселя без входа в AVM1. */
int fvm_attached_scene_command(FVM_AttachedScene *, const char *, size_t, int);

/* EN: Return malloc-owned snapshot bytes with the current epoch and timeline stop.
 * RU: Вернуть снимок в памяти malloc с поколением ролика и номером остановки. */
int fvm_attached_scene_snapshot(FVM_AttachedScene *, unsigned long, unsigned long, unsigned char **, size_t *);

#ifdef __cplusplus
}
#endif
#endif

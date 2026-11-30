/* Copyright (c) 2026 bhgv
 * EN: Native readiness hook for hosts that wait on another event source.
 * RU: Сигнал готовности хосту, который ждёт на другом источнике событий.
 */
#ifndef FVM_RENDER_QUEUE_INTERNAL_H
#define FVM_RENDER_QUEUE_INTERNAL_H /* Private render queue readiness declarations. */
#include "flashvm/render_queue.h"

#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Set or clear the native wake from the queue owner. The callback runs
 * under the queue lock and may only signal the host. A ready entry signals
 * immediately. Clearing waits for any old callback before releasing state.
 * RU: Установить или снять сигнал у владельца очереди. Колбэк под замком
 * только будит хост. Готовая запись сигналит сразу. Снятие дожидается
 * старого колбэка перед освобождением его состояния. */
void fvm_render_queue_notify(FVM_RenderQueue *queue, void (*notify)(void *), void *state);

#ifdef __cplusplus
}
#endif
#endif

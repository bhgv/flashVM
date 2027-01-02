/* FlashVM: Interpreter state, object lifetimes and shared runtime helpers: worker context.
 * File: src/core/worker_context.h.
 */

#ifndef FVM_INTERNAL_WORKER_CONTEXT_H
/* Define FVM INTERNAL WORKER CONTEXT H constant or compilation switch. */
#define FVM_INTERNAL_WORKER_CONTEXT_H
#include "flashvm/worker.h"
#include "flashvm/channel.h"
#include "../../ports/channel_sync.h"

#ifdef __cplusplus
extern "C"
{
#endif


/* Implement context bind worker for this subsystem. */
void fvm_context_bind_worker(FVM_Context *, FVM_Worker *);

/* Private owner hook installed from the worker before it invokes its script.
 * The worker calls the hook at an ordinary cooperative cancellation poll. */
typedef FVM_Result (*FVM_WorkerCheckpoint)(FVM_Context *, void *);
void fvm_worker_set_checkpoint(FVM_Worker *, FVM_WorkerCheckpoint, void *);
FVM_Result fvm_worker_checkpoint(FVM_Context *, FVM_Worker *);


/* EN: Wait once on worker's native lifecycle condition, releasing the caller's
 * held gate only after acquiring the worker lock. Return with gate held again.
 * A debugger producer must hold the same gate when publishing and waking.
 * Cancellation already set or received under the worker lock needs no timeout.
 * RU: Ждать на нативном условии worker, сняв удерживаемый gate только после
 * захвата замка worker. Вернуться с gate. Отладчик публикует и будит под тем
 * же gate. Уже выставленная или полученная отмена не требует таймера. */
void fvm_worker_wait_control(FVM_Worker *worker, FVM_PortSync *gate);


/* EN: Wake a control waiter; caller holds its predicate gate (gate -> worker).
 * Keep the worker alive until return. No guest callbacks or reverse lock order.
 * RU: Будить ожидающего; вызывающий удерживает gate предиката (gate -> worker).
 * Worker жив до возврата. Без гостевых колбэков и обратного порядка замков. */
void fvm_worker_wake_control(FVM_Worker *worker);

/* EN: Track imported AVM2 plans on the owning worker thread. A null worker reads as zero.
 * RU: Учитывать импорт планов AVM2 в потоке-владельце. Для null запрос возвращает ноль. */
void fvm_worker_note_avm2_import(FVM_Worker *worker);
int fvm_worker_has_avm2_import(const FVM_Worker *worker);

/* EN: Install a native completion signal. If the worker already finished, signal
 * immediately. The callback runs under the worker lock and must only wake the host.
 * RU: Установить нативный сигнал завершения. Для завершённого потока подать сигнал
 * сразу. Колбэк под замком только будит хост. */
void fvm_worker_notify_completion(FVM_Worker *, void (*notify)(void *), void *state);

/* EN: Publish a local worker reply and park cancellably on a process-local FIFO.
 * RU: Сигнализировать ответ потока и ожидать локальную очередь с отменой. */
void fvm_worker_signal_owner(FVM_Worker *);
int fvm_worker_cancelled(FVM_Worker *);
int fvm_worker_channel_wait(FVM_Worker *, FVM_Channel *, int sending);
int fvm_channel_wait_worker(FVM_Channel *, FVM_Worker *, int sending);
void fvm_channel_wake_worker(FVM_Channel *);


/* EN: Move the result of an exclusively owned, joined worker into empty out.
 * A string becomes malloc-owned by the caller. Return the worker's status.
 * RU: Перенести итог единственного владельца завершённого потока в пустой out.
 * Строка выделена через malloc и передаётся вызывающему. Вернуть статус потока. */
FVM_Result fvm_worker_take_output(FVM_Worker *, FVM_Value *out);
#ifdef __cplusplus
}
#endif
#endif

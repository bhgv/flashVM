/* Copyright (c) 2026 bhgv
 * EN: Install host-selected native services in an independent AS task.
 * RU: Установка выбранных хостом служб в отдельной задаче AS.
 */
#ifndef FVM_STANDARD_ASYNC_WORKER_H
#define FVM_STANDARD_ASYNC_WORKER_H
#include "flashvm/worker.h"
#include "flashvm/execution_mode.h"
#include "../core/debug_origin.h"

#define FVM_ASYNC_MAX_TASKS 32U /* Concurrent OS workers per context, including resident pane workers. */

#ifdef __cplusplus
extern "C" {
#endif

struct FVM_WorkerRecordCodec; /* Optional codec for session-backed worker values. */


/* EN: Native-only setup copied before the task starts. Never stores AS values.
 * RU: Нативная настройка, копируемая перед запуском. Значений AS не содержит. */
typedef struct FVM_AsyncWorkerSetup
{
    FVM_Result (*install)(FVM_Context *, void *); /* Runs before deserialization in the worker. */
    void *state;                                 /* Borrowed native state, independent of the owner heap. */
    void (*notify)(void *);                      /* Optional nonblocking host wake on completion. */
    struct FVM_AsyncCapture *capture; /* Private publication state, borrowed until join. */
    FVM_ExecutionMode mode;          /* Owner's copied execution policy at script launch. */
    unsigned int movie_version;      /* Active SWF language profile, or zero for a raw context. */
    int discard_result;              /* Statement launches keep effects and discard the return value. */
    FVM_DebugOrigin entry_origin;   /* Native provenance of this launch, outside serialized AS values. */
    const struct FVM_WorkerRecordCodec *record_codec; /* Static codec supplied by the session host. */
} FVM_AsyncWorkerSetup;


/* EN: Copy setup for future script tasks on this owner. Host keeps setup.state
 * valid and thread-safe until owner teardown joins its tasks.
 * RU: Скопировать настройку для будущих задач владельца. Хост удерживает
 * потокобезопасный setup.state до завершения задач при закрытии владельца. */
void fvm_async_worker_setup(FVM_Context *owner, const FVM_AsyncWorkerSetup *setup);

/* EN: Read accepted binding changes or publish current owner changes at a safe point.
 * RU: Прочитать число принятых изменений или выдать изменения владельца в безопасной точке. */
unsigned long fvm_async_owner_revision(const FVM_Context *owner);
FVM_Result fvm_async_owner_publish(FVM_Context *owner);

/* EN: Test whether a published value or completion can be received by this owner turn.
 * RU: Проверить, может ли владелец принять опубликованное значение или завершение. */
int fvm_async_owner_ready(const FVM_Context *owner);


/* EN: Start from a copied AVM1 call. Borrow setup (if set) until the worker
 * finishes; the worker calls install in its own context before executing.
 * RU: Запустить копию вызова AVM1. Заимствовать setup до конца работы.
 * Поток вызывает install в своём контексте до исполнения. */
FVM_Result fvm_worker_run_prepared(FVM_Context *owner, const FVM_Config *config,
    FVM_Object *function, unsigned int count, const FVM_Value *args, FVM_AsyncWorkerSetup *setup,
    FVM_Worker **out);

#ifdef __cplusplus
}
#endif
#endif

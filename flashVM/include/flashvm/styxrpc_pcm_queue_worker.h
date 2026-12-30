/* Copyright (c) 2026 bhgv
 * EN: One acknowledged asynchronous DQP1 operation on a native I/O worker.
 * RU: Одна подтверждаемая асинхронная операция DQP1 на нативном I/O worker.
 */
#ifndef FLASHVM_STYXRPC_PCM_QUEUE_WORKER_H
#define FLASHVM_STYXRPC_PCM_QUEUE_WORKER_H
#include "styxrpc_pcm_queue.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_StyxPcmQueueWorker FVM_StyxPcmQueueWorker; /* Owned native worker. */

typedef enum FVM_StyxPcmQueueWorkerState
{
    FVM_STYX_QUEUE_OPENING,  /* Exact device not yet confirmed. */
    FVM_STYX_QUEUE_IDLE,     /* Accept one new operation. */
    FVM_STYX_QUEUE_PENDING,  /* Accepted operation not yet acknowledged. */
    FVM_STYX_QUEUE_COMPLETE, /* Confirmed result waiting for take. */
    FVM_STYX_QUEUE_STOPPING, /* Cancellation requested. */
    FVM_STYX_QUEUE_STOPPED,  /* Cancellation finished. */
    FVM_STYX_QUEUE_FAILED    /* Sticky terminal I/O error. */
} FVM_StyxPcmQueueWorkerState;

typedef enum FVM_StyxPcmQueueOp
{
    FVM_STYX_QUEUE_NONE,     /* No operation. */
    FVM_STYX_QUEUE_STATUS,   /* Refresh exact device software FIFO. */
    FVM_STYX_QUEUE_SEND,     /* Submit one copied native S16 block. */
    FVM_STYX_QUEUE_PAUSE,    /* Set pause. */
    FVM_STYX_QUEUE_RESUME,   /* Remove pause. */
    FVM_STYX_QUEUE_CLEAR     /* Discard queued PCM. */
} FVM_StyxPcmQueueOp;

typedef struct FVM_StyxPcmQueueWorkerStatus
{
    FVM_StyxPcmQueueWorkerState state; /* Worker lifecycle. */
    FVM_StyxPcmQueueOp operation;      /* Current or completed operation. */
    FVM_Result result;                /* Operation result only in COMPLETE/FAILED. */
    FVM_StyxPcmQueueInfo info;          /* Last acknowledged in-fid software queue. */
    int info_valid;                    /* Snapshot usable; can become stale. */
    int finished;                      /* Exact fid released; thread can join. */
} FVM_StyxPcmQueueWorkerStatus;

/* EN: Copy path, borrow session until destroy; startup is not remote open.
 * Format 8000..192000 Hz and 1/2 channels. On error set out=NULL.
 * RU: Копировать путь, заимствовать session до destroy; запуск не означает
 * удалённое открытие. Формат 8000..192000 Гц и 1/2 канала. При ошибке out=NULL. */
FVM_API FVM_Result fvm_styxrpc_pcm_queue_worker_start(struct StyxClient *session, const char *path,
    unsigned rate, unsigned channels, FVM_StyxPcmQueueWorker **out);

/* EN: Admit exactly one operation in IDLE. SEND copies native S16 samples
 * (frames times channels, 1..4096/(2*channels)); other operations require
 * NULL/0. OK means mailbox admission, not remote execution. NOT_FOUND
 * means busy/stopped; ERROR means failed. No network wait on caller.
 * RU: Принять ровно одну операцию в IDLE. SEND копирует native S16
 * (frames × channels, 1..4096/(2*channels)); остальные требуют NULL/0.
 * OK — приём в mailbox, не выполнение. NOT_FOUND — занято/остановлено;
 * ERROR — отказ. Без ожидания сети в вызывающем потоке. */
FVM_API FVM_Result fvm_styxrpc_pcm_queue_worker_request(FVM_StyxPcmQueueWorker *worker,
    FVM_StyxPcmQueueOp operation, const short *samples, size_t frames);

/* EN: Copy lifecycle and last verified snapshot under short lock; no I/O.
 * Out unchanged on invalid argument. PENDING does not confirm its effect.
 * RU: Копировать состояние и последний проверенный снимок под коротким
 * mutex, без I/O. При неверном аргументе out неизменен. PENDING не подтверждение. */
FVM_API FVM_Result fvm_styxrpc_pcm_queue_worker_poll(FVM_StyxPcmQueueWorker *worker,
    FVM_StyxPcmQueueWorkerStatus *out);

/* EN: Consume the COMPLETE result once and return to IDLE. Result is in out,
 * including confirmed full-queue refusal. NOT_FOUND until complete or after
 * stop; ERROR on sticky failure. On error out unchanged (use poll for failure).
 * RU: Получить COMPLETE единожды и перейти в IDLE. Результат в out, включая
 * подтверждённый отказ заполненной FIFO. NOT_FOUND до завершения/после stop;
 * ERROR при отказе. При ошибке out неизменён (poll для состояния отказа). */
FVM_API FVM_Result fvm_styxrpc_pcm_queue_worker_take(FVM_StyxPcmQueueWorker *worker,
    FVM_StyxPcmQueueWorkerStatus *out);

/* EN: Cancel without waiting; discard unconsumed completion, never replay.
 * RU: Отменить без ожидания; отбросить неполученный результат, без повтора. */
FVM_API FVM_Result fvm_styxrpc_pcm_queue_worker_stop(FVM_StyxPcmQueueWorker *worker);

/* EN: Cancel, join and consume worker; NULL accepted. May wait; caller must
 * stop all other calls and keep session alive until return.
 * RU: Отменить, дождаться и освободить worker; NULL допустим. Может ждать;
 * остановить другие вызовы и сохранить session до возврата. */
FVM_API void fvm_styxrpc_pcm_queue_worker_destroy(FVM_StyxPcmQueueWorker *worker);

#ifdef __cplusplus
}
#endif
#endif

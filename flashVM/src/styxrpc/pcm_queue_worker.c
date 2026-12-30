/* Copyright (c) 2026 bhgv
 * EN: Single-operation mailbox for exact remote playback controls and PCM.
 * RU: Mailbox одной операции для точного удалённого управления и PCM.
 */
#include "flashvm/styxrpc_pcm_queue_worker.h"
#include "styxrpc/vfs_client.h"
#include "../../ports/channel_sync.h"
#include "../../ports/thread_port.h"
#include "../../ports/stop_flag.h"
#include <stdlib.h>
#include <string.h>


/* EN: Owner copies one block; worker alone touches the network. Mailbox stays
 * occupied until the completion is consumed, so writes cannot overtake controls.
 * RU: Владелец копирует один блок; сеть доступна только worker. Mailbox занят
 * до получения результата, записи не могут обгонять команды. */
struct FVM_StyxPcmQueueWorker
{
    struct StyxClient *session; /* Borrowed until destroy. */
    char *path;                 /* Owned selected path. */
    unsigned rate;              /* Exact input sample rate. */
    unsigned channels;          /* Exact channels. */
    FVM_PortThread *thread;      /* Owned native thread. */
    FVM_PortSync *sync;          /* Short mailbox/state lock and wake. */
    FVM_PortStopFlag cancel;     /* Atomic cancellation flag. */
    FVM_StyxPcmQueueWorkerStatus status; /* Protected by sync. */
    size_t frames;               /* Copied frames for current SEND. */
    short pcm[FVM_STYX_PCM_QUEUE_MAX_BYTES / 2U]; /* Aligned native sample block. */
};


/* EN: Cancellation borrowed by the synchronous DQP1 client.
 * RU: Отмена, заимствованная синхронным клиентом DQP1. */
static int cancelled(void *state)
{
    FVM_StyxPcmQueueWorker *w = state;
    return fvm_port_stop_flag_read(&w->cancel);
}


/* EN: Sticky terminal failure under lock, no usable stale queue observation.
 * RU: Терминальная ошибка под lock, без использования старого снимка. */
static void fail(FVM_StyxPcmQueueWorker *w, FVM_Result result)
{
    w->status.state = FVM_STYX_QUEUE_FAILED;
    w->status.result = result;
    w->status.info_valid = 0;
}


/* EN: Execute one admitted operation and refresh its actual queue status.
 * SEND refusal is nonterminal only if a fresh valid exact-fid snapshot follows.
 * RU: Выполнить принятую операцию и обновить фактическую очередь.
 * Отказ SEND нетерминален только при новом валидном снимке точного fid. */
static FVM_Result execute(FVM_StyxPcmQueueWorker *w, FVM_StyxPcmQueue *q,
    FVM_StyxPcmQueueOp op, FVM_StyxPcmQueueInfo *info, FVM_Result *operation_result)
{
    FVM_Result result = FVM_OK;
    switch (op)
    {
        case FVM_STYX_QUEUE_STATUS:
            break;
        case FVM_STYX_QUEUE_SEND:
            result = fvm_styxrpc_pcm_queue_send(q, w->pcm, w->frames);
            break;
        case FVM_STYX_QUEUE_PAUSE:
        case FVM_STYX_QUEUE_RESUME:
            result = fvm_styxrpc_pcm_queue_pause(q, op == FVM_STYX_QUEUE_PAUSE);
            break;
        case FVM_STYX_QUEUE_CLEAR:
            result = fvm_styxrpc_pcm_queue_clear(q);
            break;
        default:
            return FVM_INVALID_ARGUMENT;
    }
    if (result != FVM_OK && !(op == FVM_STYX_QUEUE_SEND && result == FVM_NOT_FOUND))
    {
        return result;
    }
    *operation_result = result;
    return fvm_styxrpc_pcm_queue_status(q, info);
}


/* EN: Sole network owner. Publish state only after acknowledged execution;
 * cancellation drops the completion, closes the exact fid and never replays.
 * RU: Единственный владелец сети. Публиковать результат после подтверждения;
 * отмена сбрасывает результат, закрывает точный fid без повтора. */
static void run(void *state)
{
    FVM_StyxPcmQueueWorker *w = state;
    FVM_StyxPcmQueue *q = NULL;
    FVM_StyxPcmQueueInfo info;
    FVM_Result result = fvm_styxrpc_pcm_queue_open(w->session, w->path, w->rate,
        w->channels, cancelled, w, &q);
    if (result == FVM_OK)
    {
        result = fvm_styxrpc_pcm_queue_status(q, &info);
    }
    fvm_port_sync_lock(w->sync);
    if (!cancelled(w))
    {
        if (result == FVM_OK)
        {
            w->status.info = info;
            w->status.info_valid = 1;
            w->status.state = FVM_STYX_QUEUE_IDLE;
        }
        else
        {
            fail(w, result);
        }
    }
    while (!cancelled(w) && w->status.state != FVM_STYX_QUEUE_FAILED)
    {
        FVM_StyxPcmQueueOp op;
        FVM_Result operation_result = FVM_OK;
        if (w->status.state != FVM_STYX_QUEUE_PENDING)
        {
            fvm_port_sync_wait(w->sync);
            continue;
        }
        op = w->status.operation;
        fvm_port_sync_unlock(w->sync);
        result = execute(w, q, op, &info, &operation_result);
        fvm_port_sync_lock(w->sync);
        if (!cancelled(w))
        {
            if (result != FVM_OK)
            {
                fail(w, result);
            }
            else
            {
                w->status.info = info;
                w->status.info_valid = 1;
                w->status.result = operation_result;
                w->status.state = FVM_STYX_QUEUE_COMPLETE;
            }
        }
    }
    fvm_port_sync_unlock(w->sync);
    fvm_styxrpc_pcm_queue_close(q);
    fvm_port_sync_lock(w->sync);
    if (w->status.state != FVM_STYX_QUEUE_FAILED)
    {
        w->status.state = FVM_STYX_QUEUE_STOPPED;
    }
    w->status.info_valid = 0;
    w->status.finished = 1;
    fvm_port_sync_unlock(w->sync);
}


/* EN: Release owned path and mailbox storage after join or failed startup.
 * RU: Освободить путь и память mailbox после join либо при ошибке запуска. */
static void release(FVM_StyxPcmQueueWorker *w)
{
    free(w->path);
    free(w);
}


/* EN/RU: Contract / Контракт: flashvm/styxrpc_pcm_queue_worker.h. */
FVM_Result fvm_styxrpc_pcm_queue_worker_start(struct StyxClient *session, const char *path,
    unsigned rate, unsigned channels, FVM_StyxPcmQueueWorker **out)
{
    FVM_StyxPcmQueueWorker *w;
    size_t length;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = NULL;
    if (!session || !path || !*path || rate < 8000 || rate > 192000 ||
        (channels != 1 && channels != 2))
    {
        return FVM_INVALID_ARGUMENT;
    }
    length = strlen(path);
    if (length > STYXRPC_VFS_PATH_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    w = calloc(1, sizeof(*w));
    if (!w)
    {
        return FVM_OUT_OF_MEMORY;
    }
    w->path = malloc(length + 1U);
    if (!w->path)
    {
        release(w);
        return FVM_OUT_OF_MEMORY;
    }
    memcpy(w->path, path, length + 1U);
    w->session = session;
    w->rate = rate;
    w->channels = channels;
    w->status.state = FVM_STYX_QUEUE_OPENING;
    w->sync = fvm_port_sync_create();
    if (!w->sync)
    {
        release(w);
        return FVM_ERROR;
    }
    w->thread = fvm_port_thread_start(run, w);
    if (!w->thread)
    {
        fvm_port_sync_destroy(w->sync);
        release(w);
        return FVM_ERROR;
    }
    *out = w;
    return FVM_OK;
}


/* EN/RU: Contract / Контракт: flashvm/styxrpc_pcm_queue_worker.h. */
FVM_Result fvm_styxrpc_pcm_queue_worker_request(FVM_StyxPcmQueueWorker *w,
    FVM_StyxPcmQueueOp op, const short *samples, size_t frames)
{
    FVM_Result result = FVM_NOT_FOUND;
    if (!w || op < FVM_STYX_QUEUE_STATUS || op > FVM_STYX_QUEUE_CLEAR ||
        (op == FVM_STYX_QUEUE_SEND ?
            (!samples || !frames || frames > FVM_STYX_PCM_QUEUE_MAX_BYTES / (2U * w->channels)) :
            (samples || frames)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_port_sync_lock(w->sync);
    if (w->status.state == FVM_STYX_QUEUE_FAILED)
    {
        result = FVM_ERROR;
    }
    else if (w->status.state == FVM_STYX_QUEUE_IDLE)
    {
        if (op == FVM_STYX_QUEUE_SEND)
        {
            memcpy(w->pcm, samples, frames * w->channels * sizeof(short));
        }
        w->frames = frames;
        w->status.operation = op;
        w->status.state = FVM_STYX_QUEUE_PENDING;
        fvm_port_sync_signal_all(w->sync);
        result = FVM_OK;
    }
    fvm_port_sync_unlock(w->sync);
    return result;
}


/* EN/RU: Contract / Контракт: flashvm/styxrpc_pcm_queue_worker.h. */
FVM_Result fvm_styxrpc_pcm_queue_worker_poll(FVM_StyxPcmQueueWorker *w,
    FVM_StyxPcmQueueWorkerStatus *out)
{
    if (!w || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_port_sync_lock(w->sync);
    *out = w->status;
    fvm_port_sync_unlock(w->sync);
    return FVM_OK;
}


/* EN/RU: Contract / Контракт: flashvm/styxrpc_pcm_queue_worker.h. */
FVM_Result fvm_styxrpc_pcm_queue_worker_take(FVM_StyxPcmQueueWorker *w,
    FVM_StyxPcmQueueWorkerStatus *out)
{
    FVM_Result result = FVM_NOT_FOUND;
    if (!w || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_port_sync_lock(w->sync);
    if (w->status.state == FVM_STYX_QUEUE_FAILED)
    {
        result = FVM_ERROR;
    }
    else if (w->status.state == FVM_STYX_QUEUE_COMPLETE)
    {
        *out = w->status;
        w->status.state = FVM_STYX_QUEUE_IDLE;
        w->status.operation = FVM_STYX_QUEUE_NONE;
        result = FVM_OK;
    }
    fvm_port_sync_unlock(w->sync);
    return result;
}


/* EN/RU: Contract / Контракт: flashvm/styxrpc_pcm_queue_worker.h. */
FVM_Result fvm_styxrpc_pcm_queue_worker_stop(FVM_StyxPcmQueueWorker *w)
{
    if (!w)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_port_sync_lock(w->sync);
    fvm_port_stop_flag_set(&w->cancel);
    if (!w->status.finished && w->status.state != FVM_STYX_QUEUE_FAILED)
    {
        w->status.state = FVM_STYX_QUEUE_STOPPING;
    }
    w->status.info_valid = 0;
    fvm_port_sync_signal_all(w->sync);
    fvm_port_sync_unlock(w->sync);
    return FVM_OK;
}


/* EN/RU: Contract / Контракт: flashvm/styxrpc_pcm_queue_worker.h. */
void fvm_styxrpc_pcm_queue_worker_destroy(FVM_StyxPcmQueueWorker *w)
{
    if (w)
    {
        fvm_styxrpc_pcm_queue_worker_stop(w);
        fvm_port_thread_join(w->thread);
        fvm_port_sync_destroy(w->sync);
        release(w);
    }
}

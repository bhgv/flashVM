/* Copyright (c) 2026 bhgv
 * EN: Native asynchronous PCM output with bounded copies and exact fid retirement.
 * RU: Нативный асинхронный вывод PCM с ограниченным копированием и закрытием точного fid.
 */
#include "flashvm/styxrpc_pcm_async.h"
#include "../../ports/channel_sync.h"
#include "../../ports/thread_port.h"
#include "../../ports/stop_flag.h"
#include <stdlib.h>
#include <string.h>

#define ASYNC_SAMPLE_BYTES (FVM_STYX_PCM_ASYNC_BLOCK_FRAMES * 4U) /* S16 stereo capacity. */


/* EN: One complete copied PCM block.
 * RU: Один полностью скопированный блок PCM. */
typedef struct PcmBlock
{
    unsigned char bytes[ASYNC_SAMPLE_BYTES]; /* Native-endian PCM. */
    size_t frames;                          /* Actual frames in the block. */
} PcmBlock;


/* EN: The reader/writer of the wire is the sole native worker. Ring count
 * includes the in-flight block so the owner cannot overwrite its bytes.
 * RU: С транспортом работает только нативный поток. Count включает
 * текущий блок, чтобы владелец не мог переписать его байты. */
struct FVM_StyxPcmAsync
{
    struct StyxClient *session; /* Borrowed attached session. */
    char *data;                 /* Owned selected path. */
    char *control;              /* Owned metadata path. */
    unsigned rate;              /* Immutable Hz. */
    unsigned channels;          /* Immutable channels. */
    FVM_PortThread *thread;     /* Owned joinable writer through platform port. */
    FVM_PortSync *sync;         /* Ring/state and wake condition; not held over I/O. */
    FVM_PortStopFlag cancel;    /* Atomic request retirement predicate. */
    FVM_StyxPcmAsyncStatus status; /* Under lock. */
    size_t head;                /* Under lock, first queued/in-flight block. */
    size_t count;               /* Under lock, total queued/in-flight blocks. */
    PcmBlock ring[FVM_STYX_PCM_ASYNC_BLOCKS];  /* Fixed transport queue. */
};


/* EN: Own a path copy independently of launcher or script storage.
 * RU: Получить собственную копию пути независимо от launcher/скрипта. */
static char *copy_path(const char *text)
{
    size_t size = strlen(text) + 1U;
    char *copy = malloc(size);
    if (copy)
    {
        memcpy(copy, text, size);
    }
    return copy;
}


/* EN: Cancellation hook borrowed by the existing synchronous adapter.
 * RU: Условие отмены, заимствованное синхронным адаптером. */
static int cancelled(void *state)
{
    FVM_StyxPcmAsync *queue = state;
    return fvm_port_stop_flag_read(&queue->cancel);
}


/* EN: Clear queue on shutdown or failure, under lock only.
 * RU: Очистить очередь при остановке/отказе, только под mutex. */
static void discard(FVM_StyxPcmAsync *queue)
{
    queue->count = 0;
    queue->status.pending_frames = 0;
}


/* EN: Mark sticky failure; no later retry or replay of uncertain writes.
 * Caller holds the lock.
 * RU: Зафиксировать отказ; без повторного открытия/отправки. Под mutex. */
static void fail(FVM_StyxPcmAsync *queue)
{
    queue->status.state = FVM_STYX_PCM_ASYNC_FAILED;
    discard(queue);
}


/* EN: Native thread opens the chosen grant and serializes whole blocks.
 * Acknowledged blocks leave the ring only on an exact successful send.
 * On cancellation no pending block is reused.
 * RU: Нативный поток открывает выбранный ресурс и сериализует блоки.
 * Блок выходит из очереди только при полном подтверждении. При отмене
 * ожидающие блоки не используются повторно. */
static void send_pcm(void *state)
{
    FVM_StyxPcmAsync *queue = state;
    FVM_StyxPcm *stream = NULL;
    FVM_Result result = fvm_styxrpc_pcm_open(queue->session, queue->data, queue->control,
        FVM_STYX_PCM_PLAYBACK, queue->rate, queue->channels, cancelled, queue, &stream);
    fvm_port_sync_lock(queue->sync);
    if (!cancelled(queue))
    {
        if (result != FVM_OK)
        {
            fail(queue);
        }
        else
        {
            queue->status.state = FVM_STYX_PCM_ASYNC_READY;
        }
    }
    while (!cancelled(queue) && queue->status.state == FVM_STYX_PCM_ASYNC_READY)
    {
        PcmBlock *block;
        FVM_MediaFrame frame = {0};
        if (!queue->count)
        {
            fvm_port_sync_wait(queue->sync);
            continue;
        }
        block = &queue->ring[queue->head];
        frame.kind = FVM_MEDIA_AUDIO;
        frame.data = block->bytes;
        frame.samples = block->frames;
        frame.size = block->frames * queue->channels * 2U;
        frame.sample_rate = queue->rate;
        frame.channels = queue->channels;
        fvm_port_sync_unlock(queue->sync);
        result = fvm_styxrpc_pcm_send(stream, &frame);
        fvm_port_sync_lock(queue->sync);
        if (!cancelled(queue))
        {
            if (result != FVM_OK)
            {
                fail(queue);
            }
            else
            {
                queue->status.pending_frames -= block->frames;
                queue->head = (queue->head + 1U) % FVM_STYX_PCM_ASYNC_BLOCKS;
                --queue->count;
            }
        }
    }
    fvm_port_sync_unlock(queue->sync);
    fvm_styxrpc_pcm_close(stream);
    fvm_port_sync_lock(queue->sync);
    if (queue->status.state != FVM_STYX_PCM_ASYNC_FAILED)
    {
        queue->status.state = FVM_STYX_PCM_ASYNC_STOPPED;
    }
    queue->status.finished = 1;
    fvm_port_sync_unlock(queue->sync);
}


/* EN: Free owned path copies and storage after all synchronization objects
 * have been released, or before they have been initialized.
 * RU: Освободить пути и память после удаления либо до создания mutex/cond. */
static void release(FVM_StyxPcmAsync *queue)
{
    free(queue->data);
    free(queue->control);
    free(queue);
}


/* EN/RU: See flashvm/styxrpc_pcm_async.h. / См. flashvm/styxrpc_pcm_async.h. */
FVM_Result fvm_styxrpc_pcm_async_start(struct StyxClient *session,
    const char *data, const char *control, unsigned rate, unsigned channels,
    FVM_StyxPcmAsync **out)
{
    FVM_StyxPcmAsync *queue;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = NULL;
    if (!session || !data || !*data || !control || !*control || !strcmp(data, control) ||
        rate < 8000U || rate > 192000U || (channels != 1 && channels != 2))
    {
        return FVM_INVALID_ARGUMENT;
    }
    queue = calloc(1, sizeof(*queue));
    if (!queue)
    {
        return FVM_OUT_OF_MEMORY;
    }
    queue->session = session;
    queue->data = copy_path(data);
    queue->control = copy_path(control);
    queue->rate = rate;
    queue->channels = channels;
    queue->status.state = FVM_STYX_PCM_ASYNC_OPENING;
    if (!queue->data || !queue->control)
    {
        release(queue);
        return FVM_OUT_OF_MEMORY;
    }
    queue->sync = fvm_port_sync_create();
    if (!queue->sync)
    {
        release(queue);
        return FVM_ERROR;
    }
    queue->thread = fvm_port_thread_start(send_pcm, queue);
    if (!queue->thread)
    {
        fvm_port_sync_destroy(queue->sync);
        release(queue);
        return FVM_ERROR;
    }
    *out = queue;
    return FVM_OK;
}


/* EN: Admit one immutable copied block, or reject without side effects.
 * No wait for space, remote fid or physical device.
 * RU: Принять один скопированный неизменяемый блок или отказать без
 * побочных эффектов. Не ждать места, fid или устройства. */
static FVM_Result write_pcm(void *state, const FVM_MediaFrame *frame)
{
    FVM_StyxPcmAsync *queue = state;
    FVM_Result result = FVM_NOT_FOUND;
    if (!frame || frame->kind != FVM_MEDIA_AUDIO || !frame->data ||
        !frame->samples || frame->samples > FVM_STYX_PCM_ASYNC_BLOCK_FRAMES ||
        frame->sample_rate != queue->rate || frame->channels != queue->channels ||
        frame->width || frame->height || frame->stride ||
        frame->size != frame->samples * queue->channels * 2U)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_port_sync_lock(queue->sync);
    if (queue->status.state == FVM_STYX_PCM_ASYNC_FAILED)
    {
        result = FVM_ERROR;
    }
    else if (queue->status.state == FVM_STYX_PCM_ASYNC_READY &&
        queue->count < FVM_STYX_PCM_ASYNC_BLOCKS)
    {
        PcmBlock *block = &queue->ring[(queue->head + queue->count) % FVM_STYX_PCM_ASYNC_BLOCKS];
        memcpy(block->bytes, frame->data, frame->size);
        block->frames = frame->samples;
        ++queue->count;
        queue->status.pending_frames += frame->samples;
        fvm_port_sync_signal_all(queue->sync);
        result = FVM_OK;
    }
    fvm_port_sync_unlock(queue->sync);
    return result;
}


/* EN: Retire queue and wake a sleeping writer. Sticky failure is preserved.
 * RU: Прекратить очередь и разбудить спящий поток. Ошибка сохраняется. */
static FVM_Result stop_pcm(void *state)
{
    FVM_StyxPcmAsync *queue = state;
    fvm_port_sync_lock(queue->sync);
    fvm_port_stop_flag_set(&queue->cancel);
    if (queue->status.state == FVM_STYX_PCM_ASYNC_READY ||
        queue->status.state == FVM_STYX_PCM_ASYNC_OPENING)
    {
        queue->status.state = FVM_STYX_PCM_ASYNC_STOPPING;
    }
    discard(queue);
    fvm_port_sync_signal_all(queue->sync);
    fvm_port_sync_unlock(queue->sync);
    return FVM_OK;
}


/* EN/RU: See flashvm/styxrpc_pcm_async.h. / См. flashvm/styxrpc_pcm_async.h. */
FVM_Result fvm_styxrpc_pcm_async_output(FVM_StyxPcmAsync *queue, FVM_MediaOutput *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memset(out, 0, sizeof(*out));
    if (!queue)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out->struct_size = sizeof(*out);
    out->userdata = queue;
    out->write = write_pcm;
    out->stop = stop_pcm;
    return FVM_OK;
}


/* EN/RU: See flashvm/styxrpc_pcm_async.h. / См. flashvm/styxrpc_pcm_async.h. */
FVM_Result fvm_styxrpc_pcm_async_status(FVM_StyxPcmAsync *queue, FVM_StyxPcmAsyncStatus *out)
{
    if (!queue || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_port_sync_lock(queue->sync);
    *out = queue->status;
    fvm_port_sync_unlock(queue->sync);
    return FVM_OK;
}


/* EN/RU: See flashvm/styxrpc_pcm_async.h. / См. flashvm/styxrpc_pcm_async.h. */
void fvm_styxrpc_pcm_async_destroy(FVM_StyxPcmAsync *queue)
{
    if (queue)
    {
        stop_pcm(queue);
        fvm_port_thread_join(queue->thread);
        fvm_port_sync_destroy(queue->sync);
        release(queue);
    }
}

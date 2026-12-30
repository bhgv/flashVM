/* Copyright (c) 2026 bhgv
 * EN: Cancellable remote PCM capture independent of the ActionScript owner.
 * RU: Отменяемый удалённый захват PCM независимо от владельца ActionScript.
 */
#include "player_pcm_capture.h"
#include "player_pcm_resample.h"
#include "flashvm/styxrpc_pcm.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_FRAMES (FVM_PAIRED_MIC_INPUT_MAX / FVM_PAIRED_MIC_BLOCKS_PER_SECOND) /* Maximum input frames/read. */


/* EN: Only the reader touches the fid and conversion grid. Queue mutations
 * use a short native mutex; the owner never waits on the wire here.
 * RU: Только читатель работает с fid и сеткой. Очередь под коротким mutex;
 * владелец здесь не ждёт транспорт. */
struct FVM_PairedMicWorker
{
    struct StyxClient *session; /* Borrowed, live until join. */
    FVM_PairedMicSource source; /* Copied descriptor, borrowed strings. */
    unsigned output_rate;        /* Immutable mono destination rate. */
    pthread_t thread;            /* Owned joinable reader. */
    pthread_mutex_t lock;        /* Protects only ring and terminal error. */
    int stopping;                /* Atomic cancel request. */
    int finished;                /* Atomic reader exit publication. */
    int failed;                  /* Under lock, no more samples deliverable. */
    size_t head;                 /* Under lock, next block to consume. */
    size_t count;                /* Under lock, number of queued blocks. */
    FVM_PairedMicBlock ring[FVM_PAIRED_MIC_QUEUE_BLOCKS]; /* Fixed copied PCM queue. */
};


/* EN: Worker-side stop predicate called by the existing StyxRPC SDK.
 * RU: Условие остановки читателя, вызываемое существующим StyxRPC SDK. */
static int cancelled(void *state)
{
    FVM_PairedMicWorker *worker = state;
    return __atomic_load_n(&worker->stopping, __ATOMIC_ACQUIRE);
}


/* EN: Admit exactly one converted block. A full ring is a terminal overrun,
 * not a silent gap; stop before more capture is requested.
 * RU: Допустить ровно один преобразованный блок. Полная очередь — ошибка,
 * а не скрытая потеря; прекратить последующий захват. */
static int publish(FVM_PairedMicWorker *worker, const FVM_PairedMicBlock *block)
{
    int accepted = 0;
    pthread_mutex_lock(&worker->lock);
    if (!cancelled(worker) && worker->count < FVM_PAIRED_MIC_QUEUE_BLOCKS)
    {
        size_t slot = (worker->head + worker->count) % FVM_PAIRED_MIC_QUEUE_BLOCKS;
        worker->ring[slot] = *block;
        ++worker->count;
        accepted = 1;
    }
    else if (!cancelled(worker))
    {
        worker->failed = 1;
        worker->count = 0;
    }
    pthread_mutex_unlock(&worker->lock);
    return accepted;
}


/* EN: Open only the selected remote source, read ordinary PCM and convert
 * to the requested mono clock. No VM state or native capture API is touched.
 * RU: Открыть только выбранный удалённый ресурс, читать обычный PCM,
 * преобразовать к частоте mono. Нет доступа к VM и локальному захвату. */
static void *read_capture(void *state)
{
    FVM_PairedMicWorker *worker = state;
    FVM_StyxPcm *stream = NULL;
    FVM_PairedMicGrid grid = {0};
    FVM_PairedMicBlock block;
    short input[INPUT_FRAMES * 2U];
    const size_t frames = worker->source.rate / FVM_PAIRED_MIC_BLOCKS_PER_SECOND;
    FVM_Result result = fvm_styxrpc_pcm_open(worker->session, worker->source.data, worker->source.control,
        FVM_STYX_PCM_CAPTURE, worker->source.rate, worker->source.channels, cancelled, worker, &stream);
    memset(&block, 0, sizeof(block));
    while (result == FVM_OK && !cancelled(worker))
    {
        FVM_MediaFrame frame;
        result = fvm_styxrpc_pcm_recv(stream, frames, input, sizeof(input) / sizeof(input[0]), &frame);
        if (result != FVM_OK || cancelled(worker))
        {
            break;
        }
        block.count = fvm_paired_mic_convert(&grid, input, frame.samples, frame.channels,
            frame.sample_rate, worker->output_rate, block.samples, FVM_PAIRED_MIC_BLOCK_SAMPLES);
        if (!block.count || !publish(worker, &block))
        {
            break;
        }
    }
    if (!cancelled(worker))
    {
        pthread_mutex_lock(&worker->lock);
        worker->failed = 1;
        worker->count = 0;
        pthread_mutex_unlock(&worker->lock);
    }
    fvm_styxrpc_pcm_close(stream);
    __atomic_store_n(&worker->finished, 1, __ATOMIC_RELEASE);
    return NULL;
}


/* EN/RU: See player_pcm_capture.h. / См. player_pcm_capture.h. */
FVM_PairedMicWorker *fvm_paired_mic_start(struct StyxClient *session,
    const FVM_PairedMicSource *source, unsigned output_rate)
{
    FVM_PairedMicWorker *worker;
    if (!session || !source || !source->data || !source->control ||
        !*source->data || !*source->control || !strcmp(source->data, source->control) ||
        source->rate < FVM_PAIRED_MIC_INPUT_MIN || source->rate > FVM_PAIRED_MIC_INPUT_MAX ||
        (source->channels != 1 && source->channels != 2) ||
        (output_rate != FVM_AVM1_MICROPHONE_LOW_HZ && output_rate != FVM_AVM1_MICROPHONE_DEFAULT_HZ &&
         output_rate != FVM_AVM1_MICROPHONE_MEDIUM_HZ && output_rate != FVM_AVM1_MICROPHONE_HIGH_HZ))
    {
        return NULL;
    }
    worker = calloc(1, sizeof(*worker));
    if (!worker)
    {
        return NULL;
    }
    worker->session = session;
    worker->source = *source;
    worker->output_rate = output_rate;
    if (pthread_mutex_init(&worker->lock, NULL))
    {
        free(worker);
        return NULL;
    }
    if (pthread_create(&worker->thread, NULL, read_capture, worker))
    {
        pthread_mutex_destroy(&worker->lock);
        free(worker);
        return NULL;
    }
    return worker;
}


/* EN/RU: See player_pcm_capture.h. / См. player_pcm_capture.h. */
void fvm_paired_mic_stop(FVM_PairedMicWorker *worker)
{
    if (worker)
    {
        __atomic_store_n(&worker->stopping, 1, __ATOMIC_RELEASE);
    }
}


/* EN/RU: See player_pcm_capture.h. / См. player_pcm_capture.h. */
int fvm_paired_mic_recv(FVM_PairedMicWorker *worker, FVM_PairedMicBlock *block)
{
    int received = 0;
    if (!worker || !block)
    {
        return -1;
    }
    pthread_mutex_lock(&worker->lock);
    if (cancelled(worker) || worker->failed)
    {
        received = -1;
    }
    else if (worker->count)
    {
        *block = worker->ring[worker->head];
        worker->head = (worker->head + 1) % FVM_PAIRED_MIC_QUEUE_BLOCKS;
        --worker->count;
        received = 1;
    }
    pthread_mutex_unlock(&worker->lock);
    return received;
}


/* EN/RU: See player_pcm_capture.h. / См. player_pcm_capture.h. */
int fvm_paired_mic_finished(const FVM_PairedMicWorker *worker)
{
    return !worker || __atomic_load_n(&worker->finished, __ATOMIC_ACQUIRE);
}


/* EN/RU: See player_pcm_capture.h. / См. player_pcm_capture.h. */
void fvm_paired_mic_destroy(FVM_PairedMicWorker *worker)
{
    if (worker)
    {
        fvm_paired_mic_stop(worker);
        pthread_join(worker->thread, NULL);
        pthread_mutex_destroy(&worker->lock);
        free(worker);
    }
}

/* Copyright (c) 2026 bhgv
 * EN: DQP1 mailbox admission, exact completion, refusal and sticky shutdown.
 * RU: Приём в mailbox DQP1, точное завершение, отказ и терминальная остановка.
 */
#define _POSIX_C_SOURCE 200809L
#include "flashvm/styxrpc_pcm_queue_worker.h"
#include "client.h"
#include <stdio.h>
#include <string.h>
#include <time.h>


/* EN: Poll in bounded one-millisecond steps, never sleep inside a public call.
 * RU: Опрос ограниченными шагами в миллисекунду, без сна внутри API. */
static void delay(void)
{
    struct timespec t = {0, 1000000L};
    nanosleep(&t, NULL);
}


/* EN: Wait for one exact expected state, optionally requiring retirement.
 * RU: Ожидать одно точное состояние, при необходимости требовать завершение. */
static int wait_state(FVM_StyxPcmQueueWorker *w, FVM_StyxPcmQueueWorkerState state,
    int finished, FVM_StyxPcmQueueWorkerStatus *out)
{
    unsigned i;
    for (i = 0; i < 2500; ++i)
    {
        if (fvm_styxrpc_pcm_queue_worker_poll(w, out) != FVM_OK)
        {
            return 0;
        }
        if (out->state == state && (!finished || out->finished))
        {
            return 1;
        }
        if (out->state == FVM_STYX_QUEUE_FAILED && state != FVM_STYX_QUEUE_FAILED)
        {
            return 0;
        }
        delay();
    }
    return 0;
}


/* EN: Take one exact completion and check duplicate consumption refusal.
 * RU: Получить одно точное завершение, проверить отказ повторного получения. */
static int take(FVM_StyxPcmQueueWorker *w, FVM_StyxPcmQueueOp op, FVM_Result result,
    size_t frames, int paused)
{
    FVM_StyxPcmQueueWorkerStatus s;
    return wait_state(w, FVM_STYX_QUEUE_COMPLETE, 0, &s) &&
        fvm_styxrpc_pcm_queue_worker_take(w, &s) == FVM_OK && s.operation == op &&
        s.result == result && s.info_valid && s.info.queued_frames == frames && s.info.paused == paused &&
        fvm_styxrpc_pcm_queue_worker_take(w, &s) == FVM_NOT_FOUND;
}


/* EN: Submit a command with no payload, then verify the acknowledged state.
 * RU: Принять команду без payload и проверить подтверждённое состояние. */
static int command(FVM_StyxPcmQueueWorker *w, FVM_StyxPcmQueueOp op, size_t frames, int paused)
{
    return fvm_styxrpc_pcm_queue_worker_request(w, op, NULL, 0) == FVM_OK &&
        fvm_styxrpc_pcm_queue_worker_request(w, FVM_STYX_QUEUE_STATUS, NULL, 0) == FVM_NOT_FOUND &&
        take(w, op, FVM_OK, frames, paused);
}


/* EN: Test real wire including copied PCM, full FIFO and strict control order;
 * mode 1 sends invalid data to provoke permanent native failure, mode 2
 * disconnects the session and confirms worker terminal retirement.
 * RU: Проверить реальный протокол, копирование PCM, заполнение FIFO и порядок;
 * mode 1 вызывает терминальную ошибку драйвера, mode 2 разрывает соединение. */
int test_queue_worker(StyxClient *c, int mode)
{
    FVM_StyxPcmQueueWorker *w = NULL;
    FVM_StyxPcmQueueWorkerStatus s;
    short samples[2048];
    size_t i;
    for (i = 0; i < 2048; ++i)
    {
        unsigned v = (unsigned char)(2*i) | ((unsigned)(unsigned char)(2*i+1) << 8);
        samples[i] = (short)(v >= 32768U ? (long)v - 65536L : (long)v);
    }
    int good = c && fvm_styxrpc_pcm_queue_worker_start(c, "audioqueue", 48000, 2, &w) == FVM_OK &&
        wait_state(w, FVM_STYX_QUEUE_IDLE, 0, &s) && s.info_valid && s.info.paused &&
        !s.info.queued_frames && s.info.capacity_frames == 1024 &&
        fvm_styxrpc_pcm_queue_worker_request(w, FVM_STYX_QUEUE_SEND, samples, 1025) == FVM_INVALID_ARGUMENT &&
        fvm_styxrpc_pcm_queue_worker_request(w, FVM_STYX_QUEUE_STATUS, samples, 1) == FVM_INVALID_ARGUMENT &&
        fvm_styxrpc_pcm_queue_worker_request(w, FVM_STYX_QUEUE_SEND, samples, 1024) == FVM_OK &&
        fvm_styxrpc_pcm_queue_worker_request(w, FVM_STYX_QUEUE_CLEAR, NULL, 0) == FVM_NOT_FOUND;
    /* The worker must use its copied samples even if the caller reuses storage. */
    memset(samples, 0, sizeof(samples));
    good = good && take(w, FVM_STYX_QUEUE_SEND, FVM_OK, 1024, 1) &&
        fvm_styxrpc_pcm_queue_worker_request(w, FVM_STYX_QUEUE_SEND, samples, 1) == FVM_OK &&
        take(w, FVM_STYX_QUEUE_SEND, FVM_NOT_FOUND, 1024, 1) &&
        command(w, FVM_STYX_QUEUE_RESUME, 1024, 0) &&
        command(w, FVM_STYX_QUEUE_PAUSE, 1024, 1) &&
        command(w, FVM_STYX_QUEUE_CLEAR, 0, 1) &&
        command(w, FVM_STYX_QUEUE_STATUS, 0, 1);
    if (good && mode)
    {
        if (mode == 2)
        {
            styxclientshutdown(c);
        }
        good = fvm_styxrpc_pcm_queue_worker_request(w,
            mode == 2 ? FVM_STYX_QUEUE_STATUS : FVM_STYX_QUEUE_SEND,
            mode == 2 ? NULL : samples, mode == 2 ? 0 : 1) == FVM_OK &&
            wait_state(w, FVM_STYX_QUEUE_FAILED, 1, &s) && !s.info_valid && s.result != FVM_OK &&
            fvm_styxrpc_pcm_queue_worker_take(w, &s) == FVM_ERROR &&
            fvm_styxrpc_pcm_queue_worker_request(w, FVM_STYX_QUEUE_CLEAR, NULL, 0) == FVM_ERROR &&
            fvm_styxrpc_pcm_queue_worker_stop(w) == FVM_OK &&
            wait_state(w, FVM_STYX_QUEUE_FAILED, 1, &s);
    }
    else if (good)
    {
        good = fvm_styxrpc_pcm_queue_worker_request(w, FVM_STYX_QUEUE_STATUS, NULL, 0) == FVM_OK &&
            fvm_styxrpc_pcm_queue_worker_stop(w) == FVM_OK &&
            wait_state(w, FVM_STYX_QUEUE_STOPPED, 1, &s) && !s.info_valid &&
            fvm_styxrpc_pcm_queue_worker_take(w, &s) == FVM_NOT_FOUND;
    }
    fvm_styxrpc_pcm_queue_worker_destroy(w);
    if (!good)
    {
        fputs("DQP1 mailbox contract failed\n", stderr);
    }
    return good;
}

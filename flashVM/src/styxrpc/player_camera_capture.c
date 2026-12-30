/* Copyright (c) 2026 bhgv
 * EN: Cancellable fixed-frame reader; latest complete picture only, no VM pointers.
 * RU: Отменяемый читатель фиксированных кадров; только последний целый кадр, без VM.
 */
#define _POSIX_C_SOURCE 200809L
#include "player_camera.h"
#include "styxrpc/vfs_client.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CAMERA_RETIRE_MS 1000L /* Bound retries of the control observation. */
#define CAMERA_RETIRE_DELAY_NS 10000000L /* Ten milliseconds between observations. */


/* EN: Three distinct frame buffers circulate between reader, mailbox and owner.
 * RU: Три разных буфера кадра переходят между читателем, mailbox и владельцем. */
struct FVM_PairedCameraWorker
{
    pthread_t thread; /* Owned reader thread. */
    pthread_mutex_t lock; /* Protect mailbox exchange; no RPC while held. */
    struct StyxClient *session; /* Borrowed namespace. */
    FVM_PairedCameraSource source; /* Immutable grant. */
    size_t bytes; /* Exact packed frame size. */
    unsigned char *scratch; /* Worker-only receive buffer. */
    unsigned char *mailbox; /* Latest frame, exchange under lock. */
    unsigned char *owner; /* Owner's current borrowed view/spare. */
    int ready; /* Mailbox contains a complete unread frame; under lock. */
    int stop; /* Atomic cancellation flag. */
    int finished; /* Atomic exit publication. */
};


/* EN: Cancellation observed by transfer on the reader thread.
 * RU: Отмена, наблюдаемая операцией передачи в потоке читателя. */
static int cancelled(void *state)
{
    FVM_PairedCameraWorker *worker = state;
    return __atomic_load_n(&worker->stop, __ATOMIC_ACQUIRE);
}


/* EN: Match exact ctl text and wait for retirement on this same authorized
 * control fid. Never retry a data open. First EOF on the retirement query
 * allows a simpler fixed-frame provider without the optional observation.
 * RU: Сверить точный ctl и дождаться завершения на том же разрешённом fid.
 * Не повторять открытие данных. Первый EOF допускает простой провайдер
 * фиксированного кадра без необязательного наблюдения. */
static int confirm_control(FVM_PairedCameraWorker *worker)
{
    StyxRpcVfsFile *ctl = NULL;
    char actual[STYXRPC_CAMERA_CTL_BYTES];
    char expected[STYXRPC_CAMERA_CTL_BYTES];
    size_t used = 0;
    int accepted = 0;
    int length = snprintf(expected, sizeof(expected), STYXRPC_CAMERA_CTL_FORMAT,
        worker->source.width, worker->source.height);
    if (cancelled(worker) || length <= 0 || (size_t)length >= sizeof(expected) ||
        styxrpc_vfs_open(worker->session, worker->source.control, STYXRPC_FILE_READ, &ctl) != STYXRPC_IO_OK)
    {
        return 0;
    }
    if (styxrpc_vfs_file_read_until(ctl, 0, actual, sizeof(actual), &used, cancelled, worker) == STYXRPC_IO_OK &&
        used == (size_t)length && !memcmp(actual, expected, used))
    {
        struct timespec start, now;
        struct timespec delay = {0, CAMERA_RETIRE_DELAY_NS};
        int observed = 0;
        if (!clock_gettime(CLOCK_MONOTONIC, &start))
        {
            while (!cancelled(worker))
            {
                unsigned char status = 0;
                if (styxrpc_vfs_file_read_until(ctl, STYXRPC_CAMERA_CTL_RETIRE_OFFSET,
                    &status, 1, &used, cancelled, worker) != STYXRPC_IO_OK)
                {
                    break;
                }
                if ((!used && !observed) || (used == 1 && status == STYXRPC_CAMERA_CTL_IDLE))
                {
                    accepted = 1;
                    break;
                }
                if (used != 1 || status != STYXRPC_CAMERA_CTL_RETIRING ||
                    clock_gettime(CLOCK_MONOTONIC, &now) ||
                    (now.tv_sec - start.tv_sec) * 1000L +
                    (now.tv_nsec - start.tv_nsec) / 1000000L >= CAMERA_RETIRE_MS)
                {
                    break;
                }
                observed = 1;
                nanosleep(&delay, NULL);
            }
        }
    }
    styxrpc_vfs_close(ctl, 0);
    return accepted && !cancelled(worker);
}


/* EN: Swap a complete picture into the one-slot mailbox, dropping only an
 * older complete picture. No allocation or copy while holding the mutex.
 * RU: Обменять целый кадр в однопозиционном mailbox, отбросив лишь старый
 * целый кадр. Под mutex нет выделения или копирования. */
static void publish(FVM_PairedCameraWorker *worker)
{
    pthread_mutex_lock(&worker->lock);
    if (!cancelled(worker))
    {
        unsigned char *old = worker->mailbox;
        worker->mailbox = worker->scratch;
        worker->scratch = old;
        worker->ready = 1;
    }
    pthread_mutex_unlock(&worker->lock);
}


/* EN: Read exact complete frames from one ordinary fid. EOF, bad acknowledgement
 * or disconnect is terminal. A bounded noncancellable open/clunk prevents
 * deferred admission races. No data retries and no local calls.
 * RU: Читать целые кадры из одного обычного fid. EOF, ошибка подтверждения
 * или разрыв терминальны. Ограниченный обычный open/clunk исключает гонку
 * отложенного допуска. Без повтора данных и локального захвата. */
static void *read_frames(void *state)
{
    FVM_PairedCameraWorker *worker = state;
    StyxRpcVfsFile *file = NULL;
    uint64_t position = 0;
    if (confirm_control(worker) &&
        styxrpc_vfs_open(worker->session, worker->source.data, STYXRPC_FILE_READ, &file) == STYXRPC_IO_OK)
    {
        while (!cancelled(worker) && worker->bytes <= UINT64_MAX - position)
        {
            size_t used = 0;
            if (styxrpc_vfs_file_read_until(file, position, worker->scratch, worker->bytes,
                &used, cancelled, worker) != STYXRPC_IO_OK || used != worker->bytes)
            {
                break;
            }
            position += used;
            publish(worker);
        }
        styxrpc_vfs_close(file, 0);
    }
    pthread_mutex_lock(&worker->lock);
    worker->ready = 0;
    pthread_mutex_unlock(&worker->lock);
    __atomic_store_n(&worker->finished, 1, __ATOMIC_RELEASE);
    return NULL;
}


/* EN: Free all distinct buffers after exit or unsuccessful thread creation.
 * RU: Освободить различные буферы после завершения или ошибки запуска. */
static void release_worker(FVM_PairedCameraWorker *worker)
{
    free(worker->scratch);
    free(worker->mailbox);
    free(worker->owner);
    pthread_mutex_destroy(&worker->lock);
    free(worker);
}


/* EN/RU: Contract in player_camera.h. / Контракт в player_camera.h. */
FVM_PairedCameraWorker *fvm_paired_camera_start(struct StyxClient *session,
    const FVM_PairedCameraSource *source)
{
    FVM_PairedCameraWorker *worker;
    if (!session || !source || !source->data || !source->control || !source->width || !source->height ||
        source->width > STYXRPC_CAMERA_MAX_EXTENT || source->height > STYXRPC_CAMERA_MAX_EXTENT)
    {
        return NULL;
    }
    worker = calloc(1, sizeof(*worker));
    if (!worker)
    {
        return NULL;
    }
    if (pthread_mutex_init(&worker->lock, NULL))
    {
        free(worker);
        return NULL;
    }
    worker->session = session;
    worker->source = *source;
    worker->bytes = (size_t)source->width * source->height * STYXRPC_CAMERA_PIXEL_BYTES;
    worker->scratch = malloc(worker->bytes);
    worker->mailbox = malloc(worker->bytes);
    worker->owner = malloc(worker->bytes);
    if (!worker->scratch || !worker->mailbox || !worker->owner ||
        pthread_create(&worker->thread, NULL, read_frames, worker))
    {
        release_worker(worker);
        return NULL;
    }
    return worker;
}


/* EN/RU: Contract in player_camera.h. / Контракт в player_camera.h. */
void fvm_paired_camera_stop(FVM_PairedCameraWorker *worker)
{
    if (worker)
    {
        __atomic_store_n(&worker->stop, 1, __ATOMIC_RELEASE);
    }
}


/* EN/RU: Contract in player_camera.h. / Контракт в player_camera.h. */
int fvm_paired_camera_finished(FVM_PairedCameraWorker *worker)
{
    return !worker || __atomic_load_n(&worker->finished, __ATOMIC_ACQUIRE);
}


/* EN/RU: Contract in player_camera.h. / Контракт в player_camera.h. */
void fvm_paired_camera_destroy(FVM_PairedCameraWorker *worker)
{
    if (worker)
    {
        fvm_paired_camera_stop(worker);
        pthread_join(worker->thread, NULL);
        release_worker(worker);
    }
}


/* EN/RU: Contract in player_camera.h. / Контракт в player_camera.h. */
int fvm_paired_camera_take(FVM_PairedCameraWorker *worker, FVM_MediaFrame *frame)
{
    int available;
    if (!worker || !frame)
    {
        return 0;
    }
    pthread_mutex_lock(&worker->lock);
    available = worker->ready && !cancelled(worker);
    if (available)
    {
        unsigned char *old = worker->owner;
        worker->owner = worker->mailbox;
        worker->mailbox = old;
        worker->ready = 0;
        memset(frame, 0, sizeof(*frame));
        frame->kind = FVM_MEDIA_VIDEO;
        frame->data = worker->owner;
        frame->size = worker->bytes;
        frame->width = worker->source.width;
        frame->height = worker->source.height;
        frame->stride = worker->source.width * STYXRPC_CAMERA_PIXEL_BYTES;
    }
    pthread_mutex_unlock(&worker->lock);
    return available;
}

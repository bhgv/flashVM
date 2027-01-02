/* Copyright (c) 2026 bhgv
 * EN: Cancellable VFS input reader, bounded FIFO with backpressure.
 * RU: Отменяемый читатель ввода VFS, ограниченная FIFO с противодавлением.
 */
#define _POSIX_C_SOURCE 200809L
#include "player_input.h"
#include "styxrpc/vfs_client.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define INPUT_RETIRE_MS 1000L /* Bound waiting for last clunked worker. */
#define INPUT_RETIRE_DELAY_NS 10000000L /* Control observation interval. */


struct FVM_PairedInputWorker
{
    pthread_t thread; /* Owned worker. */
    pthread_mutex_t lock; /* Protect FIFO only, no RPC while held. */
    pthread_cond_t space; /* Wake full FIFO on dequeue or stop. */
    struct StyxClient *session; /* Borrowed namespace. */
    FVM_PairedInputSource source; /* Copied grant. */
    StyxRpcInputEvent fifo[FVM_PAIRED_INPUT_QUEUE]; /* Ordered complete copies. */
    unsigned head; /* First occupied slot. */
    unsigned count; /* Occupied count under lock. */
    void (*notify)(void *); /* Wake owner after publication. */
    void *state; /* Borrowed until worker join. */
    int stop; /* Atomic cancellation flag. */
    int admitted; /* Atomic verification of data open. */
    int finished; /* Atomic exit publication. */
};


/* EN: Check stop from cancellable VFS read.
 * RU: Проверить отмену из отменяемого чтения VFS. */
static int cancelled(void *state)
{
    FVM_PairedInputWorker *worker = state;
    return __atomic_load_n(&worker->stop, __ATOMIC_ACQUIRE);
}


/* EN: Verify exact metadata and retirement fence on same granted ctl.
 * No repeated data opens. EOF before first observation allows simple provider.
 * RU: Проверить точные метаданные и fence завершения на выданном ctl.
 * Не повторять open данных. Первый EOF допускает простой провайдер. */
static int control_ready(FVM_PairedInputWorker *worker)
{
    StyxRpcVfsFile *ctl = NULL;
    char actual[STYXRPC_INPUT_CTL_BYTES];
    char expected[STYXRPC_INPUT_CTL_BYTES];
    size_t used = 0;
    int accepted = 0;
    int length = snprintf(expected, sizeof(expected), STYXRPC_INPUT_CTL_FORMAT, worker->source.contacts);
    if (cancelled(worker) || length <= 0 || (size_t)length >= sizeof(expected) ||
        styxrpc_vfs_open(worker->session, worker->source.control, STYXRPC_FILE_READ, &ctl) != STYXRPC_IO_OK)
    {
        return 0;
    }
    if (styxrpc_vfs_file_read_until(ctl, 0, actual, sizeof(actual), &used, cancelled, worker) == STYXRPC_IO_OK &&
        used == (size_t)length && !memcmp(actual, expected, used))
    {
        struct timespec start, now;
        struct timespec delay = {0, INPUT_RETIRE_DELAY_NS};
        int observed = 0;
        if (!clock_gettime(CLOCK_MONOTONIC, &start))
        {
            while (!cancelled(worker))
            {
                unsigned char status = 0;
                if (styxrpc_vfs_file_read_until(ctl, STYXRPC_INPUT_CTL_RETIRE_OFFSET,
                    &status, 1, &used, cancelled, worker) != STYXRPC_IO_OK)
                {
                    break;
                }
                if ((!used && !observed) || (used == 1 && status == STYXRPC_INPUT_CTL_IDLE))
                {
                    accepted = 1;
                    break;
                }
                if (used != 1 || status != STYXRPC_INPUT_CTL_RETIRING ||
                    clock_gettime(CLOCK_MONOTONIC, &now) ||
                    (now.tv_sec - start.tv_sec) * 1000L +
                    (now.tv_nsec - start.tv_nsec) / 1000000L >= INPUT_RETIRE_MS)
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


/* EN: Notify without holding the FIFO lock.
 * RU: Уведомить без удержания блокировки FIFO. */
static void notify_owner(FVM_PairedInputWorker *worker)
{
    if (worker->notify)
    {
        worker->notify(worker->state);
    }
}


/* EN: Wait without dropping any records. The owner never waits on the reader.
 * RU: Ожидать без потерь записей. Владелец никогда не ждёт читателя. */
static int publish(FVM_PairedInputWorker *worker, const StyxRpcInputEvent *event)
{
    int accepted = 0;
    pthread_mutex_lock(&worker->lock);
    while (worker->count == FVM_PAIRED_INPUT_QUEUE && !cancelled(worker))
    {
        pthread_cond_wait(&worker->space, &worker->lock);
    }
    if (!cancelled(worker))
    {
        worker->fifo[(worker->head + worker->count) % FVM_PAIRED_INPUT_QUEUE] = *event;
        ++worker->count;
        accepted = 1;
    }
    pthread_mutex_unlock(&worker->lock);
    if (accepted)
    {
        notify_owner(worker);
    }
    return accepted;
}


/* EN: Read exact complete canonical records. A malformed record, EOF or
 * transfer error retires the stream and discards undelivered transitions.
 * RU: Читать точные полные записи. Неверный формат, EOF или ошибка
 * завершает поток и отбрасывает ещё не доставленные переходы. */
static void *read_events(void *state)
{
    FVM_PairedInputWorker *worker = state;
    StyxRpcVfsFile *file = NULL;
    uint64_t position = 0;
    if (control_ready(worker) &&
        styxrpc_vfs_open(worker->session, worker->source.data, STYXRPC_FILE_READ, &file) == STYXRPC_IO_OK)
    {
        __atomic_store_n(&worker->admitted, 1, __ATOMIC_RELEASE);
        notify_owner(worker);
        while (!cancelled(worker) && STYXRPC_INPUT_BYTES <= UINT64_MAX - position)
        {
            unsigned char bytes[STYXRPC_INPUT_BYTES];
            StyxRpcInputEvent event;
            size_t used = 0;
            if (styxrpc_vfs_file_read_until(file, position, bytes, sizeof(bytes), &used,
                cancelled, worker) != STYXRPC_IO_OK || used != sizeof(bytes) ||
                !styxrpc_input_decode(bytes, sizeof(bytes), &event) ||
                (event.kind == STYXRPC_INPUT_TOUCH && !worker->source.contacts) ||
                !publish(worker, &event))
            {
                break;
            }
            position += used;
        }
        /* EN/RU: Revoke unread events before clunk / отозвать непрочитанные события до clunk. */
        fvm_paired_input_stop(worker);
        styxrpc_vfs_close(file, 0);
    }
    __atomic_store_n(&worker->finished, 1, __ATOMIC_RELEASE);
    notify_owner(worker);
    return NULL;
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
FVM_PairedInputWorker *fvm_paired_input_start(struct StyxClient *session, const FVM_PairedInputSource *source,
    void (*notify)(void *), void *state)
{
    FVM_PairedInputWorker *worker;
    if (!session || !source || !source->data || !source->control ||
        source->contacts > STYXRPC_INPUT_MAX_CONTACTS)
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
    if (pthread_cond_init(&worker->space, NULL))
    {
        pthread_mutex_destroy(&worker->lock);
        free(worker);
        return NULL;
    }
    worker->session = session;
    worker->source = *source;
    worker->notify = notify;
    worker->state = state;
    if (pthread_create(&worker->thread, NULL, read_events, worker))
    {
        pthread_cond_destroy(&worker->space);
        pthread_mutex_destroy(&worker->lock);
        free(worker);
        return NULL;
    }
    return worker;
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
void fvm_paired_input_stop(FVM_PairedInputWorker *worker)
{
    if (worker)
    {
        __atomic_store_n(&worker->stop, 1, __ATOMIC_RELEASE);
        pthread_mutex_lock(&worker->lock);
        worker->count = 0;
        pthread_cond_signal(&worker->space);
        pthread_mutex_unlock(&worker->lock);
        notify_owner(worker);
    }
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
int fvm_paired_input_finished(FVM_PairedInputWorker *worker)
{
    return !worker || __atomic_load_n(&worker->finished, __ATOMIC_ACQUIRE);
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
int fvm_paired_input_stopped(FVM_PairedInputWorker *worker)
{
    return worker && cancelled(worker);
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
int fvm_paired_input_admitted(FVM_PairedInputWorker *worker)
{
    return worker && !cancelled(worker) && __atomic_load_n(&worker->admitted, __ATOMIC_ACQUIRE);
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
int fvm_paired_input_take(FVM_PairedInputWorker *worker, StyxRpcInputEvent *event)
{
    int available;
    if (!worker || !event)
    {
        return 0;
    }
    pthread_mutex_lock(&worker->lock);
    available = worker->count && !cancelled(worker);
    if (available)
    {
        *event = worker->fifo[worker->head];
        worker->head = (worker->head + 1U) % FVM_PAIRED_INPUT_QUEUE;
        --worker->count;
        pthread_cond_signal(&worker->space);
    }
    pthread_mutex_unlock(&worker->lock);
    return available;
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
void fvm_paired_input_destroy(FVM_PairedInputWorker *worker)
{
    if (worker)
    {
        fvm_paired_input_stop(worker);
        pthread_join(worker->thread, NULL);
        pthread_cond_destroy(&worker->space);
        pthread_mutex_destroy(&worker->lock);
        free(worker);
    }
}

/* Copyright (c) 2026 bhgv
 * EN: FIFO CPU decoder worker with conservative bounded reservations.
 * RU: CPU-поток декодирования FIFO с консервативным ограничением резервов.
 */
#include "flashvm/graphics_atf_queue.h"
#include "../../../ports/channel_sync.h"
#include "../../../ports/thread_port.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>


/* EN: State protected by the queue mutex; cancellation cannot free a running job.
 * RU: Состояние защищено mutex очереди; отмена не удаляет выполняемую работу. */
typedef enum AtfJobState
{
    ATF_JOB_PENDING, /* Not started / Ожидает. */
    ATF_JOB_RUNNING, /* Worker owns payload / Вход у потока. */
    ATF_JOB_DONE,    /* Ready for owner / Готов. */
    ATF_JOB_CANCELLED /* Running but suppressed / Выполняется без результата. */
} AtfJobState;


/* EN: One queue-owned request with a full input/output reservation.
 * RU: Запрос очереди с полным резервом входа/выхода. */
typedef struct AtfJob
{
    struct AtfJob *next; /* FIFO link / Связь FIFO. */
    unsigned long ticket; /* Queue-local ID / ID очереди. */
    AtfJobState state; /* Mutex-protected / Под mutex. */
    size_t encoded; /* Exact prefix bytes / Байты ATF. */
    size_t rgba; /* Exact pixel bytes / Байты RGBA. */
    size_t reservation; /* encoded + rgba / Суммарный резерв. */
    unsigned char *data; /* Snapshot, freed by worker or cleanup / Копия входа. */
    FVM_Result result; /* Published only in DONE / Статус в DONE. */
    FVM_GraphicsAtfImage *image; /* Published only in DONE / Результат в DONE. */
} AtfJob;


/* EN: Serial owner and one native worker share only this synchronized list.
 * RU: Последовательный владелец и один поток разделяют только этот список. */
struct FVM_GraphicsAtfQueue
{
    FVM_PortSync *sync; /* Owned mutex/condition / Mutex и condition. */
    FVM_PortThread *thread; /* Owned joining thread / Поток. */
    AtfJob *head; /* Oldest outstanding job / Старейшая запись. */
    AtfJob *tail; /* Newest outstanding job / Новейшая запись. */
    unsigned int count; /* All outstanding descriptors / Все записи. */
    unsigned int max_jobs; /* Admission cap / Лимит записей. */
    size_t used; /* Conservatively reserved payload bytes / Резерв байтов. */
    size_t max_payload; /* Admission cap in bytes / Лимит байтов. */
    unsigned long last_ticket; /* Never reused or wrapped / Без повтора. */
    int stopping; /* Stop before taking another request / Остановка. */
};


/* EN: Free a detached job and any untransferred image/input; never access queue.
 * RU: Освободить отделённую запись с непереданным входом/изображением. */
static void free_job(AtfJob *job)
{
    free(job->data);
    fvm_graphics_atf_image_destroy(job->image);
    free(job);
}


/* EN: Unlink a known list member under mutex and release its reservation.
 * If keep_image is true, the caller has already taken its pointer.
 * All other payload is freed before the capacity becomes available.
 * RU: Удалить известную запись под mutex и снять резерв. При keep_image
 * вызывающий уже забрал указатель. Остальные данные удаляются до снятия резерва. */
static void remove_job(FVM_GraphicsAtfQueue *queue, AtfJob *job, int keep_image)
{
    AtfJob *previous = NULL;
    AtfJob *cursor = queue->head;
    while (cursor != job)
    {
        previous = cursor;
        cursor = cursor->next;
    }
    if (previous)
    {
        previous->next = job->next;
    }
    else
    {
        queue->head = job->next;
    }
    if (queue->tail == job)
    {
        queue->tail = previous;
    }
    if (keep_image)
    {
        job->image = NULL;
    }
    queue->used -= job->reservation;
    --queue->count;
    free_job(job);
}


/* EN: Return oldest pending job under mutex, or NULL. Bounded by max_jobs.
 * RU: Вернуть старейший ожидающий запрос под mutex либо NULL (до max_jobs). */
static AtfJob *pending(FVM_GraphicsAtfQueue *queue)
{
    AtfJob *job = queue->head;
    while (job && job->state != ATF_JOB_PENDING)
    {
        job = job->next;
    }
    return job;
}


/* EN: Persistent worker, owns running payload without holding the mutex
 * during decode. Do not retain or touch any device/VM/guest state.
 * RU: Постоянный поток владеет активным входом; decode без mutex.
 * Не удерживает и не трогает устройство/VM/состояние гостя. */
static void worker(void *opaque)
{
    FVM_GraphicsAtfQueue *queue = (FVM_GraphicsAtfQueue *)opaque;
    fvm_port_sync_lock(queue->sync);
    while (!queue->stopping)
    {
        AtfJob *job = pending(queue);
        if (!job)
        {
            fvm_port_sync_wait(queue->sync);
            continue;
        }
        job->state = ATF_JOB_RUNNING;
        fvm_port_sync_unlock(queue->sync);
        job->result = fvm_graphics_atf_image_decode(job->data, job->encoded,
            job->rgba, &job->image);
        free(job->data);
        job->data = NULL;
        fvm_port_sync_lock(queue->sync);
        if (job->state == ATF_JOB_CANCELLED || queue->stopping)
        {
            remove_job(queue, job, 0);
        }
        else
        {
            job->state = ATF_JOB_DONE;
        }
    }
    fvm_port_sync_unlock(queue->sync);
}


/* EN/RU: Public contract / Договор — graphics_atf_queue.h. */
FVM_API FVM_Result fvm_graphics_atf_queue_create(unsigned int max_jobs,
    size_t max_payload_bytes, FVM_GraphicsAtfQueue **out)
{
    FVM_GraphicsAtfQueue *queue;
    if (!out || !max_jobs || max_jobs > FVM_GRAPHICS_ATF_QUEUE_MAX_JOBS || !max_payload_bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    queue = (FVM_GraphicsAtfQueue *)calloc(1, sizeof(*queue));
    if (!queue)
    {
        return FVM_OUT_OF_MEMORY;
    }
    queue->max_jobs = max_jobs;
    queue->max_payload = max_payload_bytes;
    queue->sync = fvm_port_sync_create();
    if (!queue->sync)
    {
        free(queue);
        return FVM_ERROR;
    }
    queue->thread = fvm_port_thread_start(worker, queue);
    if (!queue->thread)
    {
        fvm_port_sync_destroy(queue->sync);
        free(queue);
        return FVM_ERROR;
    }
    *out = queue;
    return FVM_OK;
}


/* EN/RU: Public contract / Договор — graphics_atf_queue.h. */
FVM_API FVM_Result fvm_graphics_atf_queue_submit(FVM_GraphicsAtfQueue *queue,
    const void *data, size_t available_bytes, unsigned long *ticket)
{
    FVM_GraphicsAtfInfo info;
    FVM_Result result;
    size_t reserve;
    AtfJob *job;
    if (!queue || !ticket)
    {
        return FVM_INVALID_ARGUMENT;
    }
    info.struct_size = sizeof(info);
    result = fvm_graphics_atf_probe(data, available_bytes, &info);
    if (result != FVM_OK)
    {
        return result;
    }
    if (info.encoded_bytes > (size_t)-1 - info.rgba_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    reserve = info.encoded_bytes + info.rgba_bytes;

    fvm_port_sync_lock(queue->sync);
    if (queue->count >= queue->max_jobs || reserve > queue->max_payload - queue->used)
    {
        fvm_port_sync_unlock(queue->sync);
        return FVM_OUT_OF_MEMORY;
    }
    if (queue->last_ticket == ULONG_MAX)
    {
        fvm_port_sync_unlock(queue->sync);
        return FVM_ERROR;
    }
    fvm_port_sync_unlock(queue->sync);

    /* EN: Only the serialized owner submits; the worker can only reduce
     * used/count during this allocation. RU: Добавляет только владелец;
     * поток при выделении может лишь уменьшить used/count. */
    job = (AtfJob *)calloc(1, sizeof(*job));
    if (!job)
    {
        return FVM_OUT_OF_MEMORY;
    }
    job->data = (unsigned char *)malloc(info.encoded_bytes);
    if (!job->data)
    {
        free(job);
        return FVM_OUT_OF_MEMORY;
    }
    memcpy(job->data, data, info.encoded_bytes);
    job->encoded = info.encoded_bytes;
    job->rgba = info.rgba_bytes;
    job->reservation = reserve;
    job->state = ATF_JOB_PENDING;

    fvm_port_sync_lock(queue->sync);
    job->ticket = ++queue->last_ticket;
    queue->used += reserve;
    ++queue->count;
    if (queue->tail)
    {
        queue->tail->next = job;
    }
    else
    {
        queue->head = job;
    }
    queue->tail = job;
    *ticket = job->ticket;
    fvm_port_sync_signal_all(queue->sync);
    fvm_port_sync_unlock(queue->sync);
    return FVM_OK;
}


/* EN/RU: Public contract / Договор — graphics_atf_queue.h. */
FVM_API FVM_Result fvm_graphics_atf_queue_poll(FVM_GraphicsAtfQueue *queue,
    FVM_GraphicsAtfCompletion *out)
{
    AtfJob *job;
    if (!queue || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_port_sync_lock(queue->sync);
    job = queue->head;
    if (!job || job->state != ATF_JOB_DONE)
    {
        fvm_port_sync_unlock(queue->sync);
        return FVM_NOT_FOUND;
    }
    out->ticket = job->ticket;
    out->result = job->result;
    out->image = job->image;
    remove_job(queue, job, 1);
    fvm_port_sync_unlock(queue->sync);
    return FVM_OK;
}


/* EN/RU: Public contract / Договор — graphics_atf_queue.h. */
FVM_API FVM_Result fvm_graphics_atf_queue_cancel(FVM_GraphicsAtfQueue *queue,
    unsigned long ticket)
{
    AtfJob *job;
    if (!queue || !ticket)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_port_sync_lock(queue->sync);
    job = queue->head;
    while (job && job->ticket != ticket)
    {
        job = job->next;
    }
    if (!job || job->state == ATF_JOB_CANCELLED)
    {
        fvm_port_sync_unlock(queue->sync);
        return FVM_NOT_FOUND;
    }
    if (job->state == ATF_JOB_RUNNING)
    {
        job->state = ATF_JOB_CANCELLED;
    }
    else
    {
        remove_job(queue, job, 0);
    }
    fvm_port_sync_unlock(queue->sync);
    return FVM_OK;
}


/* EN/RU: Public contract / Договор — graphics_atf_queue.h. */
FVM_API void fvm_graphics_atf_queue_destroy(FVM_GraphicsAtfQueue *queue)
{
    if (!queue)
    {
        return;
    }
    fvm_port_sync_lock(queue->sync);
    queue->stopping = 1;
    fvm_port_sync_signal_all(queue->sync);
    fvm_port_sync_unlock(queue->sync);
    fvm_port_thread_join(queue->thread);
    while (queue->head)
    {
        remove_job(queue, queue->head, 0);
    }
    fvm_port_sync_destroy(queue->sync);
    free(queue);
}

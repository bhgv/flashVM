/* Copyright (c) 2026 bhgv
 * EN: Exact per-fid playback: stage fragmented bytes, commit whole frames.
 * RU: Точное воспроизведение на fid: накопить байты, передать целые кадры.
 */
#include "pcm_queue_fid.h"
#include "styxrpc/pcm_queue.h"
#include <stdlib.h>
#include <string.h>

struct DvmPcmQueueFid
{
    const DvmPcmQueueDriver *driver; /* Borrowed immutable driver. */
    void *handle;                   /* Owned device; NULL after fatal failure. */
    DvmPcmFormat format;            /* Exact native S16LE format. */
    uint64_t position;              /* Monotonic staging byte offset. */
    size_t staged;                  /* Bytes not submitted to the device. */
    unsigned char block[STYXRPC_PCM_QUEUE_BLOCK]; /* Staging storage. */
    unsigned char snapshot[STYXRPC_PCM_QUEUE_STATUS_SIZE]; /* Stable read snapshot. */
    size_t snapshot_next;           /* Expected continuation; 0 means invalid. */
};

/* EN: All queue callbacks are mandatory for publishing this capability.
 * RU: Для публикации возможности обязательны все callback очереди. */
int dvm_pcm_queue_driver_valid(const DvmPcmQueueDriver *d)
{
    return d && d->open && d->status && d->submit && d->pause && d->clear && d->close;
}

/* EN: Retire an uncertain fid immediately, including its native queue.
 * RU: Немедленно прекратить неопределённый fid вместе с его очередью. */
static int retire(DvmPcmQueueFid *f)
{
    if (f->handle)
    {
        f->driver->close(f->handle);
        f->handle = NULL;
    }
    f->staged = 0;
    f->snapshot_next = 0;
    return 0;
}

/* EN: Read actual device state, rejecting inconsistent native counts.
 * RU: Прочитать реальное состояние устройства, отклонить неверные размеры. */
static int status(DvmPcmQueueFid *f, StyxRpcPcmQueueStatus *s)
{
    size_t queued, capacity;
    int paused;
    size_t frame = 2U * f->format.channels;
    if (!f->handle || !f->driver->status(f->handle, &queued, &capacity, &paused) ||
        !capacity || capacity % frame || queued % frame || queued > capacity ||
        capacity / frame > STYXRPC_PCM_QUEUE_MAX_FRAMES || (paused != 0 && paused != 1))
    {
        return retire(f);
    }
    s->rate = f->format.rate;
    s->channels = f->format.channels;
    s->flags = paused ? STYXRPC_PCM_QUEUE_PAUSED : 0;
    s->capacity_frames = (uint32_t)(capacity / frame);
    s->queued_frames = (uint32_t)(queued / frame);
    s->staged_bytes = (uint32_t)f->staged;
    s->position = f->position;
    return 1;
}

/* EN: Prepare one paused, empty, exactly formatted device.
 * RU: Подготовить одно пустое устройство на паузе с точным форматом. */
DvmPcmQueueFid *dvm_pcm_queue_fid_open(const DvmPcmQueueDriver *d, void *state, DvmPcmFormat format)
{
    if (!dvm_pcm_queue_driver_valid(d) || !dvm_pcm_valid(format))
    {
        return NULL;
    }
    DvmPcmQueueFid *f = calloc(1, sizeof(*f));
    if (!f)
    {
        return NULL;
    }
    f->driver = d;
    f->format = format;
    StyxRpcPcmQueueStatus s;
    if (!d->open(state, format, &f->handle) || !f->handle ||
        !status(f, &s) || s.queued_frames || !s.flags)
    {
        dvm_pcm_queue_fid_close(f);
        return NULL;
    }
    return f;
}

/* EN: A read at zero starts a stable snapshot; partial reads continue it.
 * RU: Чтение с нуля начинает устойчивый снимок; частичные чтения продолжают его. */
int dvm_pcm_queue_fid_read(DvmPcmQueueFid *f, uint64_t offset, void *bytes, size_t size,
    size_t *used, DvmPcmCancel cancel, void *state)
{
    *used = 0;
    if (!f->handle || (cancel && cancel(state)))
    {
        return retire(f);
    }
    if (!size || offset >= sizeof(f->snapshot))
    {
        return 1;
    }
    if (offset == 0)
    {
        StyxRpcPcmQueueStatus s;
        if (!status(f, &s) || !styxrpc_pcm_queue_encode(&s, f->snapshot, sizeof(f->snapshot)))
        {
            return retire(f);
        }
    }
    else if (offset != f->snapshot_next)
    {
        return 0;
    }
    size_t left = sizeof(f->snapshot) - (size_t)offset;
    size_t take = size < left ? size : left;
    memcpy(bytes, f->snapshot + (size_t)offset, take);
    if (cancel && cancel(state))
    {
        return retire(f);
    }
    f->snapshot_next = (size_t)offset + take;
    *used = take;
    return 1;
}

/* EN: Execute a single acknowledged command; full queue is a clean refusal.
 * RU: Выполнить одну подтверждаемую команду; полная очередь — чистый отказ. */
static int command(DvmPcmQueueFid *f, uint64_t offset, size_t *used)
{
    StyxRpcPcmQueueStatus s;
    if (!status(f, &s))
    {
        return 0;
    }
    if (offset == STYXRPC_PCM_QUEUE_COMMIT)
    {
        size_t frame = 2U * f->format.channels;
        if (!f->staged || f->staged % frame)
        {
            return 0;
        }
        if (f->staged / frame > s.capacity_frames - s.queued_frames)
        {
            return 1; /* Acknowledged zero bytes; no device effect. */
        }
        if (!f->driver->submit(f->handle, f->block, f->staged))
        {
            return retire(f);
        }
        f->staged = 0;
    }
    else if (offset == STYXRPC_PCM_QUEUE_CLEAR)
    {
        if (!f->driver->clear(f->handle))
        {
            return retire(f);
        }
        f->staged = 0;
    }
    else if (offset == STYXRPC_PCM_QUEUE_PAUSE || offset == STYXRPC_PCM_QUEUE_RESUME)
    {
        if (f->staged)
        {
            return 0;
        }
        if (!f->driver->pause(f->handle, offset == STYXRPC_PCM_QUEUE_PAUSE))
        {
            return retire(f);
        }
    }
    else
    {
        return 0;
    }
    *used = 1;
    return 1;
}

/* EN: Stage exact consecutive bytes or write a one-byte command at a high
 * offset. Cancellation after any effect retires the device, never replays.
 * RU: Накопить последовательные байты либо записать однобайтную команду
 * по большому смещению. Отмена после эффекта прекращает устройство, без повтора. */
int dvm_pcm_queue_fid_write(DvmPcmQueueFid *f, uint64_t offset, const void *bytes, size_t size,
    size_t *used, DvmPcmCancel cancel, void *state)
{
    *used = 0;
    if (!f->handle || (cancel && cancel(state)))
    {
        return retire(f);
    }
    f->snapshot_next = 0;
    if (offset >= STYXRPC_PCM_QUEUE_COMMIT)
    {
        if (size != 1 || *(const unsigned char *)bytes != 1 || !command(f, offset, used))
        {
            return 0;
        }
    }
    else
    {
        if (offset != f->position || size > sizeof(f->block) - f->staged ||
            size > STYXRPC_PCM_QUEUE_COMMIT - offset)
        {
            return 0;
        }
        if (size)
        {
            memcpy(f->block + f->staged, bytes, size);
        }
        f->staged += size;
        f->position += size;
        *used = size;
    }
    if (cancel && cancel(state))
    {
        *used = 0;
        return retire(f);
    }
    return 1;
}

/* EN: Close without draining or publishing uncommitted bytes.
 * RU: Закрыть без ожидания проигрывания и публикации накопленных байт. */
void dvm_pcm_queue_fid_close(DvmPcmQueueFid *f)
{
    if (f)
    {
        retire(f);
        free(f);
    }
}

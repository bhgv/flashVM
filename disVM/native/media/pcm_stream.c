/* Copyright (c) 2026 bhgv
 * EN: Preserve PCM frame boundaries across arbitrary VFS byte requests.
 * RU: Сохранять границы PCM-кадров при произвольных байтовых запросах VFS.
 */
#include "pcm.h"
#include <stdlib.h>
#include <string.h>


/* EN: Byte-level state owned exclusively by one open fid.
 * RU: Байтовое состояние принадлежит одному открытому fid. */
struct DvmPcmStream
{
    const DvmPcmDriver *driver; /* Borrowed immutable callback table. */
    void *handle;              /* Owned device handle. */
    uint64_t position;         /* Next admitted byte offset. */
    unsigned direction;        /* Immutable capture or playback. */
    size_t frame;              /* Bytes in an interleaved sample frame. */
    size_t pending;            /* Capture tail / playback prefix bytes. */
    unsigned char tail[4];     /* At most one partial stereo frame. */
    int failed;                /* Backend effects no longer replayable. */
};


/* EN: Check rate/channel limits; no device access.
 * RU: Проверить ограничения частоты и каналов, без доступа к устройству. */
int dvm_pcm_valid(DvmPcmFormat format)
{
    return format.rate >= 8000U && format.rate <= 192000U &&
        (format.channels == 1U || format.channels == 2U);
}


/* EN: Allocate and open one exact stream; publish only on success.
 * RU: Выделить и открыть точный поток; опубликовать только при успехе. */
DvmPcmStream *dvm_pcm_open(const DvmPcmDriver *driver, void *state,
    unsigned direction, DvmPcmFormat format)
{
    if (!driver || !driver->open || !driver->close || !dvm_pcm_valid(format) ||
        (direction != DVM_PCM_CAPTURE && direction != DVM_PCM_PLAYBACK) ||
        (direction == DVM_PCM_CAPTURE && !driver->recv) ||
        (direction == DVM_PCM_PLAYBACK && !driver->send))
    {
        return NULL;
    }
    DvmPcmStream *stream = calloc(1, sizeof(*stream));
    if (!stream)
    {
        return NULL;
    }
    if (!driver->open(state, direction, format, &stream->handle))
    {
        free(stream);
        return NULL;
    }
    stream->driver = driver;
    stream->direction = direction;
    stream->frame = 2U * format.channels;
    return stream;
}


/* EN: Check stream/direction, exact offset, buffer and cancellation before
 * moving any data. Reset used on every failure. A stale offset is refused.
 * RU: Проверить поток, направление, смещение, буфер и отмену до передачи.
 * Обнулить used при ошибке. Устаревшее смещение отклонить. */
static int admit(DvmPcmStream *stream, unsigned direction, uint64_t offset,
    const void *bytes, size_t count, size_t *used, DvmPcmCancel cancel, void *state)
{
    if (!used)
    {
        return 0;
    }
    *used = 0;
    if (!stream || stream->failed || stream->direction != direction ||
        stream->position != offset || (count && !bytes) ||
        count > UINT64_MAX - offset)
    {
        return 0;
    }
    if (cancel && cancel(state))
    {
        return 0;
    }
    return 1;
}


/* EN: Retire on cancellation after effects, or acknowledge the exact prefix.
 * RU: Прекратить поток при отмене после эффекта или подтвердить точный префикс. */
static int finish(DvmPcmStream *stream, size_t count, size_t *used,
    DvmPcmCancel cancel, void *state)
{
    if (cancel && cancel(state))
    {
        stream->failed = 1;
        return 0;
    }
    stream->position += count;
    *used = count;
    return 1;
}


/* EN: Serve arbitrary byte reads, buffering the surplus of one PCM frame.
 * No backend call exceeds DVM_PCM_BLOCK or includes a fractional frame.
 * RU: Обслужить байтовое чтение, сохраняя излишек одного кадра PCM.
 * Вызовы драйвера не превышают DVM_PCM_BLOCK и содержат целые кадры. */
int dvm_pcm_recv(DvmPcmStream *stream, uint64_t offset, void *bytes, size_t capacity,
    size_t *used, DvmPcmCancel cancel, void *state)
{
    if (!admit(stream, DVM_PCM_CAPTURE, offset, bytes, capacity, used, cancel, state))
    {
        return 0;
    }
    unsigned char *out = bytes;
    size_t done = 0;
    while (done < capacity)
    {
        size_t remaining = capacity - done;
        if (stream->pending)
        {
            size_t take = remaining < stream->pending ? remaining : stream->pending;
            memcpy(out + done, stream->tail + stream->frame - stream->pending, take);
            stream->pending -= take;
            done += take;
        }
        else
        {
            size_t block = remaining < DVM_PCM_BLOCK ? remaining : DVM_PCM_BLOCK;
            block -= block % stream->frame;
            if (block)
            {
                if (!stream->driver->recv(stream->handle, out + done, block, cancel, state))
                {
                    stream->failed = 1;
                    return 0;
                }
                done += block;
            }
            else
            {
                if (!stream->driver->recv(stream->handle, stream->tail, stream->frame, cancel, state))
                {
                    stream->failed = 1;
                    return 0;
                }
                stream->pending = stream->frame;
            }
        }
    }
    return finish(stream, done, used, cancel, state);
}


/* EN: Serve arbitrary byte writes, preserving one incomplete frame until
 * the next request. Accepted bytes may still be queued, not played.
 * RU: Обслужить байтовую запись, сохраняя неполный кадр до следующего
 * запроса. Подтверждённые байты могут ещё находиться в очереди. */
int dvm_pcm_send(DvmPcmStream *stream, uint64_t offset, const void *bytes, size_t count,
    size_t *used, DvmPcmCancel cancel, void *state)
{
    if (!admit(stream, DVM_PCM_PLAYBACK, offset, bytes, count, used, cancel, state))
    {
        return 0;
    }
    const unsigned char *in = bytes;
    size_t done = 0;
    while (done < count)
    {
        size_t remaining = count - done;
        if (stream->pending || remaining < stream->frame)
        {
            size_t room = stream->frame - stream->pending;
            size_t take = remaining < room ? remaining : room;
            memcpy(stream->tail + stream->pending, in + done, take);
            stream->pending += take;
            done += take;
            if (stream->pending == stream->frame)
            {
                if (!stream->driver->send(stream->handle, stream->tail, stream->frame, cancel, state))
                {
                    stream->failed = 1;
                    return 0;
                }
                stream->pending = 0;
            }
        }
        else
        {
            size_t block = remaining < DVM_PCM_BLOCK ? remaining : DVM_PCM_BLOCK;
            block -= block % stream->frame;
            if (!stream->driver->send(stream->handle, in + done, block, cancel, state))
            {
                stream->failed = 1;
                return 0;
            }
            done += block;
        }
    }
    return finish(stream, done, used, cancel, state);
}


/* EN: Drop queued partial frames and consume the device/stream exactly once.
 * RU: Отбросить неполные кадры и освободить устройство/поток ровно один раз. */
void dvm_pcm_close(DvmPcmStream *stream)
{
    if (stream)
    {
        stream->driver->close(stream->handle);
        free(stream);
    }
}

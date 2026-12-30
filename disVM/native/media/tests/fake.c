/* Copyright (c) 2026 bhgv
 * EN: Exact deterministic PCM byte sequences, no real device or music.
 * RU: Точные детерминированные PCM-байты, без устройства или музыки.
 */
#include "fake.h"
#include <stdlib.h>


/* EN: Per-open position and frame size.
 * RU: Позиция и размер кадра на открытие. */
typedef struct FakeHandle
{
    FakePcm *state;  /* Borrowed counters. */
    size_t position; /* Exact backend byte position. */
    size_t frame;    /* Frame size in bytes. */
} FakeHandle;


/* EN: Open an oracle of the requested format and direction; count success.
 * RU: Открыть оракул нужного формата и направления; учесть успех. */
static int fake_open(void *state, unsigned direction, DvmPcmFormat format, void **out)
{
    (void)direction;
    FakeHandle *handle = calloc(1, sizeof(*handle));
    if (!handle)
    {
        return 0;
    }
    handle->state = state;
    handle->frame = 2U * format.channels;
    ++handle->state->opened;
    *out = handle;
    return 1;
}


/* EN: Produce sequential bytes, or wait for exact request cancellation.
 * RU: Выдать последовательные байты либо ждать отмену точного запроса. */
static int fake_recv(void *opaque, void *bytes, size_t count, DvmPcmCancel cancel, void *state)
{
    FakeHandle *handle = opaque;
    if (!count || count > DVM_PCM_BLOCK || count % handle->frame)
    {
        return 0;
    }
    if (handle->state->cancel_capture && handle->position >= 10000U)
    {
        if (!cancel)
        {
            return 0;
        }
        while (!cancel(state))
        {
            /* Test-only spin: peer retires this exact request within its budget. */
        }
        ++handle->state->cancelled;
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        ((unsigned char *)bytes)[i] = (unsigned char)(handle->position + i);
    }
    handle->position += count;
    handle->state->read_bytes += count;
    return 1;
}


/* EN: Verify exact contiguous output without device side effects.
 * RU: Проверить непрерывный вывод без эффектов физического устройства. */
static int fake_send(void *opaque, const void *bytes, size_t count, DvmPcmCancel cancel, void *state)
{
    FakeHandle *handle = opaque;
    if (!count || count > DVM_PCM_BLOCK || count % handle->frame ||
        handle->state->fail_send || (cancel && cancel(state)))
    {
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (((const unsigned char *)bytes)[i] != (unsigned char)(handle->position + i))
        {
            return 0;
        }
    }
    handle->position += count;
    handle->state->written_bytes += count;
    return 1;
}


/* EN: Retire one handle and count the close.
 * RU: Освободить один handle и учесть закрытие. */
static void fake_close(void *opaque)
{
    FakeHandle *handle = opaque;
    ++handle->state->closed;
    free(handle);
}

const DvmPcmDriver fake_pcm = {fake_open, fake_recv, fake_send, fake_close};

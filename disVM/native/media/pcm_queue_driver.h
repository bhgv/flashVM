/* Copyright (c) 2026 bhgv
 * EN: Optional per-open playback FIFO driver, independent of RPC.
 * RU: Необязательный драйвер FIFO воспроизведения на открытие, независимый от RPC.
 */
#ifndef DVM_MEDIA_PCM_QUEUE_DRIVER_H
#define DVM_MEDIA_PCM_QUEUE_DRIVER_H
#include "pcm.h"

/* EN: Open paused and empty. All operations on a handle are serialized;
 * different handles are independent. status reports bytes and exact pause
 * state, never DAC position. submit accepts a whole aligned count within
 * available capacity, without waiting for playback. Failure is terminal.
 * RU: Открыть пустую очередь на паузе. Операции handle сериализованы,
 * разные handle независимы. status сообщает байты и точную паузу, не ЦАП.
 * submit принимает целый выровненный блок в пределах свободного места без
 * ожидания воспроизведения. Ошибка терминальна. */
typedef struct DvmPcmQueueDriver
{
    int (*open)(void *state, DvmPcmFormat format, void **handle);
    int (*status)(void *handle, size_t *queued, size_t *capacity, int *paused);
    int (*submit)(void *handle, const void *bytes, size_t count);
    int (*pause)(void *handle, int paused);
    int (*clear)(void *handle);
    void (*close)(void *handle);
} DvmPcmQueueDriver;
#endif

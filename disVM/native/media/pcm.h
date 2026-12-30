/* Copyright (c) 2026 bhgv
 * EN: C-only PCM provider contract, independent of the VM and transport.
 * RU: Контракт PCM-провайдера на C, независимый от VM и транспорта.
 */
#ifndef DVM_MEDIA_PCM_H
#define DVM_MEDIA_PCM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DVM_PCM_CAPTURE 1U   /* Capture direction. */
#define DVM_PCM_PLAYBACK 2U  /* Playback direction. */
#define DVM_PCM_BLOCK 4096U  /* Maximum aligned backend transaction in bytes. */


/* EN: One immutable S16LE interleaved stream format.
 * RU: Один неизменяемый формат чередующихся каналов S16LE. */
typedef struct DvmPcmFormat
{
    unsigned rate;     /* Samples per second per channel, 8000..192000. */
    unsigned channels; /* One or two channels. */
} DvmPcmFormat;

typedef int (*DvmPcmCancel)(void *state); /* Nonzero when current request retired. */


/* EN: Open one device per fid. Transfers accept whole frames only and return
 * 1 after the entire block, or 0 on failure/cancel (possibly partial effects).
 * The stream retires on failure; no backend request is replayed. Each open
 * owns its handle. Calls on different handles can run concurrently.
 * RU: Открыть устройство на fid. Передача целых кадров: 1 после полного
 * блока либо 0 при ошибке/отмене (возможен частичный эффект).
 * При ошибке поток прекращается, повторов нет. Handle принадлежит открытию.
 * Вызовы с разными handle могут выполняться одновременно. */
typedef struct DvmPcmDriver
{
    int (*open)(void *state, unsigned direction, DvmPcmFormat format, void **handle);
    int (*recv)(void *handle, void *bytes, size_t count, DvmPcmCancel cancel, void *state);
    int (*send)(void *handle, const void *bytes, size_t count, DvmPcmCancel cancel, void *state);
    void (*close)(void *handle); /* Consume successful open; discard queued data, do not drain. */
} DvmPcmDriver;

typedef struct DvmPcmStream DvmPcmStream; /* Owned one-direction byte stream. */


/* EN: Validate a format without opening a device; return 1 or 0.
 * RU: Проверить формат без открытия устройства; вернуть 1 или 0. */
int dvm_pcm_valid(DvmPcmFormat format);


/* EN: Open one direction with borrowed driver/state and exact format.
 * Return owned stream or NULL; driver state must outlive the stream.
 * RU: Открыть одно направление с заимствованными driver/state и точным
 * форматом. Вернуть поток либо NULL; state живёт дольше потока. */
DvmPcmStream *dvm_pcm_open(const DvmPcmDriver *driver, void *state,
    unsigned direction, DvmPcmFormat format);


/* EN: Read capacity or write count bytes at the next byte offset. Buffer
 * incomplete frames across requests. Return 1 with exact acknowledged used
 * count or 0 with used=0. Optional cancel/state borrowed during transfer.
 * A canceled/failed backend transaction makes the stream unusable.
 * Serialize read/write and close on each stream.
 * RU: Прочитать capacity или записать count байт по очередному смещению.
 * Сохранять неполные кадры между запросами. Вернуть 1 с точным used
 * либо 0 с used=0. Необязательные cancel/state заимствованы на время передачи.
 * Отменённая/неудачная транзакция выводит поток из работы. Вызовы одного
 * потока и close должны быть сериализованы. */
int dvm_pcm_recv(DvmPcmStream *stream, uint64_t offset, void *bytes, size_t capacity,
    size_t *used, DvmPcmCancel cancel, void *state);
int dvm_pcm_send(DvmPcmStream *stream, uint64_t offset, const void *bytes, size_t count,
    size_t *used, DvmPcmCancel cancel, void *state);


/* EN: Consume the stream; drop any incomplete frame. NULL is harmless.
 * RU: Освободить поток, отбросить неполный кадр. NULL допустим. */
void dvm_pcm_close(DvmPcmStream *stream);

#ifdef __cplusplus
}
#endif
#endif

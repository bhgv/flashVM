/* Copyright (c) 2026 bhgv
 * EN: DQP1 positional PCM queue protocol on one ordinary RDWR fid.
 * RU: Позиционный протокол PCM-очереди DQP1 на одном обычном RDWR fid.
 */
#ifndef STYXRPC_PCM_QUEUE_H
#define STYXRPC_PCM_QUEUE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_PCM_QUEUE_STATUS_SIZE 40U /* Exact snapshot bytes. */
#define STYXRPC_PCM_QUEUE_BLOCK 4096U /* Maximum staged bytes. */
#define STYXRPC_PCM_QUEUE_MAX_FRAMES 262144U /* Bound on device FIFO capacity. */
#define STYXRPC_PCM_QUEUE_COMMIT (UINT64_C(1) << 62) /* Command offset: submit staging. */
#define STYXRPC_PCM_QUEUE_PAUSE (STYXRPC_PCM_QUEUE_COMMIT + 1U) /* Command offset: pause. */
#define STYXRPC_PCM_QUEUE_RESUME (STYXRPC_PCM_QUEUE_COMMIT + 2U) /* Command offset: resume. */
#define STYXRPC_PCM_QUEUE_CLEAR (STYXRPC_PCM_QUEUE_COMMIT + 3U) /* Command offset: discard. */
#define STYXRPC_PCM_QUEUE_PAUSED 1U /* Status flag: paused. */

/* EN: Exact format, software FIFO and next staging offset, not DAC time.
 * RU: Точный формат, программная FIFO и смещение записи, не время ЦАП. */
typedef struct StyxRpcPcmQueueStatus
{
    uint32_t rate;            /* Samples per second per channel. */
    uint32_t channels;        /* One or two. */
    uint32_t flags;           /* Confirmed paused bit. */
    uint32_t capacity_frames; /* FIFO capacity in sample frames. */
    uint32_t queued_frames;   /* Frames still in software FIFO. */
    uint32_t staged_bytes;    /* Bytes not submitted to FIFO. */
    uint64_t position;        /* Confirmed next staging offset. */
} StyxRpcPcmQueueStatus;

/* EN: Encode/decode exactly 40 bytes. Return 0 without changing output
 * on invalid size, magic, reserved bits or inconsistent fields.
 * RU: Кодировать/декодировать ровно 40 байт. При неверном размере, сигнатуре,
 * резервных битах либо противоречивых полях вернуть 0 без изменения выхода. */
int styxrpc_pcm_queue_encode(const StyxRpcPcmQueueStatus *status, void *bytes, size_t size);
int styxrpc_pcm_queue_decode(const void *bytes, size_t size, StyxRpcPcmQueueStatus *status);

#ifdef __cplusplus
}
#endif
#endif

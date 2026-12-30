/* Copyright (c) 2026 bhgv
 * EN: Bounded asynchronous DisVM PCM output, without a physical-playback clock.
 * RU: Ограниченный асинхронный вывод PCM DisVM без часов физического воспроизведения.
 */
#ifndef FLASHVM_STYXRPC_PCM_ASYNC_H
#define FLASHVM_STYXRPC_PCM_ASYNC_H
#include "styxrpc_pcm.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_STYX_PCM_ASYNC_BLOCK_FRAMES 1024U /* Maximum sample frames per accepted write. */
#define FVM_STYX_PCM_ASYNC_BLOCKS 8U          /* Maximum blocks including one in-flight write. */

typedef struct FVM_StyxPcmAsync FVM_StyxPcmAsync; /* Owned native output worker. */


/* EN: Lifecycle of the exact selected remote fid (not the playback device).
 * RU: Жизненный цикл точного выбранного fid (не физического устройства). */
typedef enum FVM_StyxPcmAsyncState
{
    FVM_STYX_PCM_ASYNC_OPENING,  /* Metadata/open not yet confirmed. */
    FVM_STYX_PCM_ASYNC_READY,    /* Accept bounded PCM copies. */
    FVM_STYX_PCM_ASYNC_STOPPING, /* Cancellation requested; thread not necessarily exited. */
    FVM_STYX_PCM_ASYNC_STOPPED,  /* Cancellation finished. */
    FVM_STYX_PCM_ASYNC_FAILED    /* Terminal error, possibly retiring transport. */
} FVM_StyxPcmAsyncState;


/* EN: One atomic snapshot of the transport queue. No physical sample estimate.
 * RU: Один атомарный снимок транспортной очереди. Без оценки проигранных семплов. */
typedef struct FVM_StyxPcmAsyncStatus
{
    FVM_StyxPcmAsyncState state; /* Worker lifecycle. */
    size_t pending_frames;      /* Accepted frames not yet fully acknowledged; zero after retirement. */
    int finished;               /* Worker has released its resources and may be joined. */
} FVM_StyxPcmAsyncStatus;


/* EN: Copy explicit paths, start a native worker; no network I/O on caller.
 * Borrow session until destroy. Format 8000..192000 Hz, mono or stereo S16.
 * Return OK on thread startup, NOT proof of remote open. On error out=NULL.
 * RU: Скопировать явные пути, начать нативный поток без I/O у вызывающего.
 * Session заимствован до destroy. 8000..192000 Гц, mono/stereo S16.
 * OK — запуск потока, НЕ подтверждение открытия. При ошибке out=NULL. */
FVM_API FVM_Result fvm_styxrpc_pcm_async_start(struct StyxClient *session,
    const char *data, const char *control, unsigned rate, unsigned channels,
    FVM_StyxPcmAsync **out);


/* EN: Supply a borrowed FVM_MediaOutput. Write copies complete frames on
 * READY, no partial admission. NOT_FOUND while opening/full/stopped;
 * ERROR on terminal failure, INVALID_ARGUMENT on wrong geometry.
 * Stop cancels and drops pending blocks without waiting or reopening.
 * RU: Выдать заимствованный FVM_MediaOutput. Write целиком копирует кадры
 * в READY. NOT_FOUND при открытии/заполнении/остановке; ERROR при отказе,
 * INVALID_ARGUMENT при неверном формате. Stop отменяет и отбрасывает
 * ожидающие блоки без ожидания и повторного открытия. */
FVM_API FVM_Result fvm_styxrpc_pcm_async_output(FVM_StyxPcmAsync *queue, FVM_MediaOutput *out);


/* EN: Copy status under a short lock; no wire I/O. Pending frames are NOT
 * the device's queued or played frames. Error leaves out untouched.
 * RU: Скопировать статус под коротким mutex, без I/O. Pending — НЕ число
 * семплов в очереди устройства или проигранных. Ошибка не меняет out. */
FVM_API FVM_Result fvm_styxrpc_pcm_async_status(FVM_StyxPcmAsync *queue, FVM_StyxPcmAsyncStatus *out);


/* EN: Cancel, join and consume queue (NULL accepted). Remove callbacks
 * first. May block; use after finished or session shutdown, never in AS.
 * RU: Отменить, дождаться и освободить очередь (NULL допустим).
 * Сначала снять callback. Может ждать; после finished или остановки
 * сессии, не в AS. */
FVM_API void fvm_styxrpc_pcm_async_destroy(FVM_StyxPcmAsync *queue);

#ifdef __cplusplus
}
#endif
#endif

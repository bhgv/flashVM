/* Copyright (c) 2026 bhgv
 * EN: Explicit controllable playback over a selected DisVM VFS fid.
 * RU: Явное управляемое воспроизведение через выбранный DisVM VFS fid.
 */
#ifndef FLASHVM_STYXRPC_PCM_QUEUE_H
#define FLASHVM_STYXRPC_PCM_QUEUE_H
#include "styxrpc_pcm.h"
#ifdef __cplusplus
extern "C" {
#endif

#define FVM_STYX_PCM_QUEUE_MAX_BYTES 4096U /* Max staged PCM bytes. */

typedef struct FVM_StyxPcmQueue FVM_StyxPcmQueue; /* Owned exact opened fid. */
typedef struct FVM_StyxPcmQueueInfo
{
    unsigned rate;           /* Samples per second per channel. */
    unsigned channels;       /* One or two channels. */
    unsigned capacity_frames; /* Max software FIFO frames. */
    unsigned queued_frames;   /* Actual queued software frames. */
    int paused;                             /* Confirmed device pause state. */
} FVM_StyxPcmQueueInfo;

/* EN: All calls serialized on a host I/O worker; never implicit/local paths.
 * open starts paused and empty, retains one exact fid; stop/state borrowed.
 * RU: Все вызовы сериализованы на I/O worker; без неявных/локальных путей.
 * open начинает пустым на паузе, удерживает точный fid; stop/state заимствованы. */
FVM_API FVM_Result fvm_styxrpc_pcm_queue_open(struct StyxClient *session, const char *path,
    unsigned rate, unsigned channels, FVM_StyxPcmStop stop, void *state, FVM_StyxPcmQueue **out);

/* EN: Return confirmed state, not DAC time. Leave out unchanged on failure.
 * RU: Вернуть подтверждённое состояние, не время ЦАП. При ошибке out не менять. */
FVM_API FVM_Result fvm_styxrpc_pcm_queue_status(FVM_StyxPcmQueue *queue, FVM_StyxPcmQueueInfo *out);

/* EN: Submit one nonempty native S16 block (max 4096 bytes). FVM_NOT_FOUND
 * means no room or retired; no data was accepted on this call. FVM_ERROR
 * retires on an uncertain effect, never replay. Confirmed queue != played.
 * RU: Отправить один непустой блок native S16 (до 4096 байт). FVM_NOT_FOUND:
 * нет места либо fid прекращён; новых данных не принято. FVM_ERROR прекращает
 * fid при неопределённом эффекте, без повтора. Очередь не означает проигрывание. */
FVM_API FVM_Result fvm_styxrpc_pcm_queue_send(FVM_StyxPcmQueue *queue, const short *samples, size_t frames);

/* EN: Confirm pause/resume or discard queued data; failure retires the fid.
 * RU: Подтвердить паузу/пуск либо сброс очереди; ошибка прекращает fid. */
FVM_API FVM_Result fvm_styxrpc_pcm_queue_pause(FVM_StyxPcmQueue *queue, int paused);
FVM_API FVM_Result fvm_styxrpc_pcm_queue_clear(FVM_StyxPcmQueue *queue);

/* EN: Consume the fid (NULL allowed); no implicit drain or reopen.
 * RU: Освободить fid (NULL допустим); без неявного drain или переоткрытия. */
FVM_API void fvm_styxrpc_pcm_queue_close(FVM_StyxPcmQueue *queue);

#ifdef __cplusplus
}
#endif
#endif

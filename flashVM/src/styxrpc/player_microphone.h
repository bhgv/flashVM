/* Copyright (c) 2026 bhgv
 * EN: Paired player's microphone owner lifecycle and explicit VFS selection.
 * RU: Жизненный цикл микрофона владельца парного плеера и явный выбор VFS.
 */
#ifndef FVM_STYXRPC_PLAYER_MICROPHONE_H
#define FVM_STYXRPC_PLAYER_MICROPHONE_H
#include "player_pcm_capture.h"
#include "flashvm/styxrpc_playback.h"


/* EN: One session's capture controller. Initialize all fields to zero.
 * RU: Управление захватом одной сессии. Инициализировать поля нулями. */
typedef struct FVM_PairedMicrophone
{
    FVM_PairedMicSource source;     /* Explicit, borrowed launch arguments. */
    struct StyxClient *session;    /* Borrowed session, alive through destroy. */
    FVM_PairedMicWorker *worker;    /* Owned worker or NULL. */
    unsigned long epoch;           /* Last observed movie generation. */
    unsigned long worker_epoch;    /* Generation for which capture began. */
    unsigned rate;                 /* Worker output rate. */
    int retiring;                  /* Worker has been intentionally cancelled. */
    int unavailable;               /* Failure latched for this movie. */
    int mute_pending;              /* Owner must notify this movie before restart. */
} FVM_PairedMicrophone;


/* EN: Parse four borrowed launch arguments (data, control, rate, channels)
 * into source. Return 1 on success, 0 with source untouched on bad input.
 * RU: Разобрать четыре заимствованных аргумента (data, control, rate, channels).
 * Вернуть 1 при успехе, 0 без изменения source при ошибке. */
int fvm_paired_microphone_parse(FVM_PairedMicSource *source, char *const *args);


/* EN: Register the selected grant in a newly prepared context. No device I/O.
 * RU: Зарегистрировать выбранный ресурс в новом контексте. Без I/O устройства. */
FVM_Result fvm_paired_microphone_setup(FVM_PairedMicrophone *mic, FVM_Context *context);


/* EN: Owner safe point: retire obsolete readers, dispatch bounded PCM or
 * failure callbacks and start capture on script demand. Reduce wait_ms while
 * running a worker. Never join a running worker or wait for network I/O.
 * RU: Безопасная точка владельца: отменить старые читатели, вызвать
 * ограниченную доставку PCM/ошибки, начать захват по запросу скрипта.
 * Сократить wait_ms при живом читателе. Не ждать работающий поток или сеть. */
FVM_Result fvm_paired_microphone_poll(FVM_PairedMicrophone *mic,
    FVM_StyxRpcPlayback *playback, int *wait_ms);

#endif

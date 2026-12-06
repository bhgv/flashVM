/* Copyright (c) 2026 bhgv
 * EN: Owner-local debugger state and the .state command/status adapter.
 * RU: Состояние отладчика у владельца и адаптер команд и состояния .state.
 */
#ifndef FVM_STYXRPC_PLAYBACK_DEBUG_H
#define FVM_STYXRPC_PLAYBACK_DEBUG_H
#include "flashvm/styxrpc_playback.h"

#define PLAYBACK_DEBUG_FUNCTION_MAX 127U /* Maximum command function-name bytes. */
#define PLAYBACK_DEBUG_SOURCE_MAX 256U /* Maximum UTF-8 bytes in a source command or location. */
#define PLAYBACK_DEBUG_POINTS_MAX 896U /* Maximum bytes for source-point rows in .state. */
#define PLAYBACK_DEBUG_SNAPSHOT_MAX 3328U /* Leaves room for the base sample in the 4096-byte .state. */
#define PLAYBACK_DEBUG_FRAMES_MAX 4U /* Innermost frames included in .state. */
#define PLAYBACK_DEBUG_LOCALS_MAX 4U /* Copied raw locals per visible frame. */

typedef struct PlaybackDebug
{
    StyxRpcServer *server;   /* Borrowed paired server; owner steps it at a stop. */
    int attached;            /* Current context has an installed callback. */
    int ticking;             /* Timeline owner can stop without recursive dispatch. */
    int stopped;             /* Live AVM1 activation is held inside the callback. */
    int resume;              /* Controller accepted continue or step for this stop. */
    unsigned long stop;      /* Last stop ID, retained across movie replacement. */
    size_t length;           /* Copied text bytes exposed while stopped. */
    char snapshot[PLAYBACK_DEBUG_SNAPSHOT_MAX]; /* Copied labels and stack, no VM references. */
} PlaybackDebug;


/* EN: Enable debugger commands for playback, borrowing server until playback retires.
 * RU: Включить команды отладчика у playback, заимствуя server до завершения. */
void fvm_styxrpc_debug_init(FVM_StyxRpcPlayback *playback, StyxRpcServer *server);


/* EN: Install the actual AVM1 callback on the paused owner; propagate VM errors.
 * An embedding host without a registered server keeps its own debug hook.
 * RU: Установить колбэк AVM1 на паузе у владельца; вернуть ошибки VM.
 * Встраивающий хост без сервера сохраняет собственный обработчик. */
FVM_Result fvm_styxrpc_debug_attach(FVM_StyxRpcPlayback *playback);


/* EN: Append native debugger data to the current .state sample, or zero if absent.
 * RU: Дописать данные отладчика в снимок .state или вернуть ноль при отсутствии. */
size_t fvm_styxrpc_debug_sample(const PlaybackDebug *debug, char *bytes, size_t capacity);

/* EN: Copy enabled source coordinates into a bounded .state section.
 * RU: Скопировать активные точки исходника в ограниченную секцию .state. */
size_t fvm_styxrpc_debug_points(FVM_Context *context, char *bytes, size_t capacity);


/* EN: Append copied frame roots and owned data edges while the action is stopped.
 * RU: Дописать копии корней кадра и связей собственных данных при остановке. */
void fvm_styxrpc_debug_watch(PlaybackDebug *debug, FVM_Context *context, size_t frames);
#endif

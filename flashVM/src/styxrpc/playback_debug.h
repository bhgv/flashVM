/* Copyright (c) 2026 bhgv
 * EN: Owner-local debugger state and the .state command/status adapter.
 * RU: Состояние отладчика у владельца и адаптер команд и состояния .state.
 */
#ifndef FVM_STYXRPC_PLAYBACK_DEBUG_H
#define FVM_STYXRPC_PLAYBACK_DEBUG_H
#include "flashvm/styxrpc_playback.h"
#include "../core/debug_tasks.h"
#include "../core/movie_debug/attached_scene.h"

typedef struct PlaybackDebug
{
    StyxRpcServer *server;   /* Borrowed paired server; owner steps it at a stop. */
    FVM_AttachedScene *scene; /* Owned copied scene, reset at image replacement. */
    int scene_supported;     /* The control SDK can serve copied scene snapshots. */
    int attached;            /* Current context has an installed callback. */
    int ticking;             /* Timeline owner can stop without recursive dispatch. */
    int enter_source;        /* Seek the caller source after leaving a call. */
    int pause_pending;      /* A timeline pause is armed at the next action. */
    int resume;              /* Controller accepted continue or step for this stop. */
    FVM_DebugSnapshot sample; /* Latest owner-copied snapshot and stop token. */
    FVM_DebugWatchIndex *watch_index; /* Borrowed by the timeline's callback while stopped. */
    FVM_DebugWatchQuery watch_query;  /* Exact coordinates of a verified reply. */
    FVM_DebugWatchPage watch_page;    /* Latest copied response for this playback owner. */
} PlaybackDebug;

/* EN: Request a pause or resume on the timeline and all live workers.
 * RU: Запросить паузу или продолжение шкалы и всех живых потоков. */
int fvm_styxrpc_debug_group(FVM_StyxRpcPlayback *, int pause);

/* EN: Inspect own fields for a counted exact-stop request on the paired target.
 * RU: Скопировать собственные поля по запросу с точной остановкой парной цели. */
int fvm_styxrpc_watch_command(FVM_StyxRpcPlayback *, const char *, size_t);

/* Copy the task list and the selected VM's debug sample into the same snapshot. */
size_t fvm_styxrpc_debug_tasks_sample(FVM_StyxRpcPlayback *, char *, size_t);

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

#endif

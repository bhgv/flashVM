/* Copyright (c) 2026 bhgv
 * EN: Owner-local debugger state and the .state command/status adapter.
 * RU: Состояние отладчика у владельца и адаптер команд и состояния .state.
 */
#ifndef FVM_STYXRPC_PLAYBACK_DEBUG_H
#define FVM_STYXRPC_PLAYBACK_DEBUG_H
#include "flashvm/styxrpc_playback.h"
#include "../core/debug_snapshot.h"

typedef struct PlaybackDebug
{
    StyxRpcServer *server;   /* Borrowed paired server; owner steps it at a stop. */
    int attached;            /* Current context has an installed callback. */
    int ticking;             /* Timeline owner can stop without recursive dispatch. */
    int resume;              /* Controller accepted continue or step for this stop. */
    FVM_DebugSnapshot sample; /* Latest owner-copied snapshot and stop token. */
} PlaybackDebug;

typedef struct PlaybackTasks PlaybackTasks; /* Optional owner/worker debugger rendezvous. */
typedef struct PlaybackTask PlaybackTask;   /* One lifetime-scoped AS worker registration. */

/* Commands from the playback owner to the selected worker's safe point. */
typedef enum PlaybackTaskCommand
{
    PLAYBACK_TASK_IDLE,   /* No pending control. */
    PLAYBACK_TASK_PAUSE,  /* Break at the next owner checkpoint. */
    PLAYBACK_TASK_RESUME, /* Continue the current validated stop. */
    PLAYBACK_TASK_STEP,   /* Resume to the next AVM1 action. */
    PLAYBACK_TASK_NEXT    /* Resume to an action at or above the current call depth. */
} PlaybackTaskCommand;

/* Create the optional registry before publishing an attached debugger. */
PlaybackTasks *fvm_styxrpc_debug_tasks_create(void);

/* Retire it after every registered worker has left its context. */
void fvm_styxrpc_debug_tasks_destroy(PlaybackTasks *);

/* Return selection to the timeline after replacing the current movie. */
void fvm_styxrpc_debug_tasks_reset(PlaybackTasks *);

/* Register a worker on its own thread and obtain a lifetime-scoped record. */
PlaybackTask *fvm_styxrpc_debug_task_attach(PlaybackTasks *, FVM_Context *);

/* Remove the record from the worker before its context is destroyed. */
void fvm_styxrpc_debug_task_detach(PlaybackTask *);

/* Issue a session-wide stop token, including stops in the timeline. */
unsigned long fvm_styxrpc_debug_stop_id(PlaybackTasks *);

/* Select a live worker ID or zero for the timeline. */
int fvm_styxrpc_debug_task_select(PlaybackTasks *, unsigned long id);

/* Queue control on the selected worker. Return -1 for the timeline.
 * If expected is supplied, reject a selection change before doing either. */
int fvm_styxrpc_debug_task_command(PlaybackTasks *, PlaybackTaskCommand, unsigned long stop,
                                  const unsigned long *expected);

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

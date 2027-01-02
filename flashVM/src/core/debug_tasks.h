/* Copyright (c) 2026 bhgv
 * EN: Native rendezvous for debugging independent AVM1 and AVM2 task owners.
 * RU: Нативный обмен при отладке независимых владельцев задач AVM1 и AVM2.
 */
#ifndef FVM_CORE_DEBUG_TASKS_H
#define FVM_CORE_DEBUG_TASKS_H
#include "debug_snapshot.h"
#include "../standard/async_worker.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_DebugTasks FVM_DebugTasks; /* Optional owner/worker debugger rendezvous. */
typedef struct FVM_DebugTask FVM_DebugTask;   /* One lifetime-scoped AS worker registration. */

/* Commands from the playback owner to the selected worker's safe point. */
typedef enum FVM_DebugTaskCommand
{
    FVM_DEBUG_TASK_IDLE,   /* No pending control. */
    FVM_DEBUG_TASK_PAUSE,  /* Break at the next owner checkpoint. */
    FVM_DEBUG_TASK_RESUME, /* Continue the current validated stop. */
    FVM_DEBUG_TASK_STEP,   /* Resume to the next bytecode instruction. */
    FVM_DEBUG_TASK_NEXT,   /* Resume to an instruction at or above the current call depth. */
    FVM_DEBUG_TASK_FINISH, /* Resume to the caller of the stopped action. */
    FVM_DEBUG_TASK_SOURCE_STEP,   /* Seek another mapped line, entering calls. */
    FVM_DEBUG_TASK_SOURCE_NEXT,   /* Seek another mapped line at current depth or above. */
    FVM_DEBUG_TASK_SOURCE_FINISH  /* Finish and seek a mapped line in the caller. */
} FVM_DebugTaskCommand;

/* Create the optional registry before publishing an attached debugger. */
FVM_DebugTasks *fvm_debug_tasks_create(void);


/* EN: Set a nonblocking, native-only notice borrowed until task teardown.
 * Called by the owner; callback may execute under the native task latch.
 * RU: Установить неблокирующий нативный сигнал до teardown задач.
 * Вызывает владелец; callback может выполняться под нативным latch. */
void fvm_debug_tasks_set_notice(FVM_DebugTasks *, void (*notice)(void *), void *state);

/* Retire it after every registered worker has left its context. */
void fvm_debug_tasks_destroy(FVM_DebugTasks *);

/* EN: Request cancellation before waking registered workers of a retiring
 * target. The caller retains the registry and joins workers after this call.
 * RU: Запросить отмену перед пробуждением потоков закрываемой цели.
 * Вызывающий сохраняет реестр и затем дожидается выхода потоков. */
void fvm_debug_tasks_cancel(FVM_DebugTasks *);

/* EN: Set the owner-local image for future workers and select the timeline.
 * RU: Назначить образ владельца для будущих потоков и выбрать шкалу времени. */
void fvm_debug_tasks_set_sources(FVM_DebugTasks *, const FVM_Context *);


/* EN: Share the updated catalog with future workers without changing the selected task.
 * RU: Передать каталог будущим потокам, не меняя выбранную задачу. */
void fvm_debug_tasks_refresh_sources(FVM_DebugTasks *, const FVM_Context *);

/* Register a worker on its own thread and obtain a lifetime-scoped record. */
FVM_DebugTask *fvm_debug_task_attach(FVM_DebugTasks *, FVM_Context *);

/* EN: Publish a copied ABC point change to the timeline and its worker safe points.
 * RU: Передать копию изменения точки ABC шкале времени и рабочим потокам. */
FVM_Result fvm_debug_tasks_abc_point(FVM_DebugTasks *, FVM_Context *, const char *path,
    unsigned long line, int enabled, const char *condition, size_t condition_size);

/* Remove the record from the worker before its context is destroyed. */
void fvm_debug_task_detach(FVM_DebugTask *);

/* Issue a session-wide stop token, including stops in the timeline. */
unsigned long fvm_debug_stop_id(FVM_DebugTasks *);

/* Select a live worker ID or zero for the timeline. */
int fvm_debug_task_select(FVM_DebugTasks *, unsigned long id);

/* EN: Ask the selected stopped worker for one copied page. Wait for its reply
 * or stop/selection/registry invalidation, without time-based sampling.
 * RU: Запросить копию страницы у выбранного остановленного потока. Ждать
 * ответа или смены остановки/выбора/закрытия реестра без опроса по времени. */
int fvm_debug_tasks_watch(FVM_DebugTasks *, const FVM_DebugWatchQuery *, FVM_DebugWatchPage *);

/* Queue control on the selected worker. Return -1 for the timeline.
 * If expected is supplied, reject a selection change before doing either. */
int fvm_debug_task_command(FVM_DebugTasks *, FVM_DebugTaskCommand, unsigned long stop,
                                  const unsigned long *expected);


/* EN: Pause all running workers or resume all stopped workers under one latch.
 * RU: Запросить паузу у всех работающих или продолжить остановленные задачи. */
void fvm_debug_tasks_group(FVM_DebugTasks *, int pause);

/* EN: One copied row. Its task ID is stable until the target is closed.
 * RU: Копия одной строки. ID задачи неизменен до закрытия цели. */
typedef struct FVM_DebugTaskRow
{
    unsigned long id;  /* Session task identifier. */
    char state;        /* r running, p pause pending, s stopped. */
} FVM_DebugTaskRow;

/* EN: Copy list and selected stop under one latch. A retired worker keeps its ID.
 * All outputs belong to the caller. No VM references escape the owner thread.
 * RU: Скопировать список и остановку под одним замком. ID завершённой задачи
 * сохраняется. Результаты принадлежат вызывающему; ссылки VM не передаются. */
typedef struct FVM_DebugTaskView
{
    unsigned long selected; /* Zero denotes the timeline, sampled by its owner. */
    unsigned int count;    /* Initialized prefix of rows. */
    int live;              /* The selected worker remains registered. */
    unsigned long unit;    /* Source unit of the worker stop, when mapped. */
    unsigned long line;    /* Source line of the worker stop, when mapped. */
    char abc_source[FVM_DEBUG_SOURCE_MAX + 1]; /* Copied ABC debugfile at a mapped stop. */
    FVM_DebugSnapshot stop; /* Selected stopped worker, or empty. */
    FVM_DebugTaskRow rows[FVM_ASYNC_MAX_TASKS]; /* Registered worker states. */
} FVM_DebugTaskView;

void fvm_debug_tasks_read(FVM_DebugTasks *, FVM_DebugTaskView *);

#ifdef __cplusplus
}
#endif
#endif

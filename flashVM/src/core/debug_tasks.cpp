/* Copyright (c) 2026 bhgv
 * EN: Select AS worker contexts and exchange copied stops with the playback owner.
 * RU: Выбирать рабочие контексты AS и передавать владельцу копии остановок.
 */
#include "debug_tasks.h"
#include "debug_watch_mailbox.hpp"
#include "worker_context.h"
#include "source_debug_view.h"
#include "../jit/abc_debug_points.hpp"
#include "../jit/mode_internal.hpp"
#include "flashvm/source_debug.h"
#include "../../ports/channel_sync.h"
#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include <new>

#define FVM_DEBUG_TASK_CANCEL_WAIT_MS 50UL /* Check cancellation even while the owner is joining. */

/* All listed workers share one latch for registration, selection and copied stops. */
struct FVM_DebugTasks
{
    FVM_DebugSourceSet *sources;            /* Shared source catalog retained until the movie changes. */
    FVM_AbcDebugPoints *abc_points;         /* Native snapshot, borrowed only under sync. */
    unsigned long abc_revision;             /* Generation of the copied ABC point table. */
    FVM_PortSync *sync;                     /* Held only for native control data. */
    FVM_DebugTask *workers[FVM_ASYNC_MAX_TASKS]; /* Owned registrations, removed by the workers. */
    unsigned long last_id;                  /* Never recycle IDs during a session. */
    unsigned long last_stop;                /* Unique across timeline and worker stops. */
    bool closing;                           /* Stop every wait on retirement. */
    unsigned long selected;                 /* Zero for timeline, even a retired selection keeps its ID. */
};

/* No VM or activation pointers cross from the worker into the playback owner. */
struct FVM_DebugTask
{
    FVM_DebugTasks *tasks;        /* Borrowed through worker teardown. */
    FVM_Worker *worker;          /* Borrowed on the worker thread for cancellation only. */
    FVM_DebugSnapshot *stop;         /* Stack-owned copied snapshot, published under the latch. */
    FVM_DebugWatchMailbox *watch;    /* Stack-owned page mailbox published during a stop. */
    unsigned long unit;          /* Mapped unit of the currently held activation. */
    unsigned long line;          /* Mapped line of the currently held activation. */
    char abc_source[FVM_DEBUG_SOURCE_MAX + 1]; /* Copied debugfile for a mapped ABC stop. */
    unsigned long abc_revision;               /* Latest point table admitted by this worker. */
    unsigned long id;            /* Stable identity shown in the selector. */
    bool pausing;               /* This worker observed a queued pause at its checkpoint. */
    bool enter_source;          /* This worker seeks a line after returning. */
    unsigned int slot;           /* Registry position reserved until detach. */
    FVM_DebugTaskCommand command; /* One outstanding pause/resume command. */
};


#include "debug_task_points.inc"


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
FVM_DebugTasks *fvm_debug_tasks_create(void)
{
    FVM_DebugTasks *tasks = static_cast<FVM_DebugTasks *>(calloc(1, sizeof(*tasks)));
    if (tasks)
    {
        tasks->sync = fvm_port_sync_create();
        if (!tasks->sync)
        {
            free(tasks);
            tasks = NULL;
        }
    }
    return tasks;
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
void fvm_debug_tasks_destroy(FVM_DebugTasks *tasks)
{
    if (tasks)
    {
        fvm_debug_release_sources(tasks->sources);
        delete tasks->abc_points;
        fvm_port_sync_destroy(tasks->sync);
        free(tasks);
    }
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
void fvm_debug_tasks_cancel(FVM_DebugTasks *tasks)
{
    if (tasks)
    {
        fvm_port_sync_lock(tasks->sync);
        for (unsigned int slot = 0; slot < FVM_ASYNC_MAX_TASKS; ++slot)
        {
            if (tasks->workers[slot])
            {
                fvm_worker_stop(tasks->workers[slot]->worker);
            }
        }
        tasks->closing = true;
        fvm_port_sync_signal_all(tasks->sync);
        fvm_port_sync_unlock(tasks->sync);
    }
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
unsigned long fvm_debug_stop_id(FVM_DebugTasks *tasks)
{
    unsigned long id = 0;
    fvm_port_sync_lock(tasks->sync);
    if (tasks->last_stop < ULONG_MAX)
    {
        id = ++tasks->last_stop;
    }
    fvm_port_sync_unlock(tasks->sync);
    return id;
}


/* EN: Stop only this worker. The playback owner can still dispatch other FIDs.
 * RU: Остановить только этот поток. Владелец продолжит обслуживать остальные fid. */
static FVM_Result task_breakpoint(FVM_Context *context, const FVM_DebugBreakpoint *point, void *state)
{
    FVM_DebugTask *task = static_cast<FVM_DebugTask *>(state);
    FVM_DebugTasks *tasks = task->tasks;
    FVM_DebugSnapshot copied = {};
    FVM_DebugWatchIndex index;
    FVM_DebugWatchMailbox watch = {};
    FVM_DebugTaskCommand command;
    FVM_DebugSourcePosition source;
    int mapped;
    int cancelled = 0;
    if (task->enter_source)
    {
        task->enter_source = false;
        if (!point->line && fvm_debug_step_source(context, 0) == FVM_OK)
        {
            return FVM_OK;
        }
    }
    copied.stop = fvm_debug_stop_id(tasks);
    if (!copied.stop || !fvm_debug_capture_snapshot(&copied, context, point, &index))
    {
        return FVM_ERROR;
    }
    copied.stopped = 1;
    mapped = point->line && fvm_debug_current_source(context, &source) == FVM_OK;
    fvm_port_sync_lock(tasks->sync);
    if (task->pausing && task->command != FVM_DEBUG_TASK_PAUSE && !tasks->closing)
    {
        task->pausing = false;
        fvm_port_sync_unlock(tasks->sync);
        fvm_debug_watch_release(&index);
        return FVM_OK;
    }
    task->pausing = false;
    task->command = FVM_DEBUG_TASK_IDLE;
    task->unit = mapped ? source.module_id : 0;
    task->line = mapped ? source.line : 0;
    task->abc_source[0] = 0;
    if (mapped && !source.module_id && source.source && source.source_size <= FVM_DEBUG_SOURCE_MAX)
    {
        memcpy(task->abc_source, source.source, source.source_size);
        task->abc_source[source.source_size] = 0;
    }
    task->stop = &copied;
    task->watch = &watch;
    while (!tasks->closing && task->command == FVM_DEBUG_TASK_IDLE)
    {
        if (watch.pending)
        {
            fvm_debug_watch_answer(context, index, watch, tasks->sync);
        }
        if (tasks->closing || task->command != FVM_DEBUG_TASK_IDLE ||
            fvm_worker_stop_requested(task->worker, &cancelled) != FVM_OK || cancelled ||
            !fvm_port_sync_wait_ms(tasks->sync, FVM_DEBUG_TASK_CANCEL_WAIT_MS))
        {
            break;
        }
    }
    command = tasks->closing ? FVM_DEBUG_TASK_IDLE : task->command;
    task->command = FVM_DEBUG_TASK_IDLE;
    task->stop = NULL;
    task->watch = NULL;
    fvm_port_sync_signal_all(tasks->sync);
    fvm_port_sync_unlock(tasks->sync);
    fvm_debug_watch_release(&index);
    if (command == FVM_DEBUG_TASK_IDLE ||
        fvm_worker_stop_requested(task->worker, &cancelled) != FVM_OK || cancelled)
    {
        return FVM_ERROR;
    }
    if (command == FVM_DEBUG_TASK_SOURCE_STEP || command == FVM_DEBUG_TASK_SOURCE_NEXT)
    {
        if (mapped && fvm_debug_step_source(context, command == FVM_DEBUG_TASK_SOURCE_NEXT) == FVM_OK)
        {
            return FVM_OK;
        }
        command = command == FVM_DEBUG_TASK_SOURCE_STEP ? FVM_DEBUG_TASK_STEP : FVM_DEBUG_TASK_NEXT;
    }
    if (command == FVM_DEBUG_TASK_STEP)
    {
        return fvm_debug_step_action(context);
    }
    if (command == FVM_DEBUG_TASK_NEXT)
    {
        return fvm_debug_next_action(context);
    }
    if (command == FVM_DEBUG_TASK_FINISH || command == FVM_DEBUG_TASK_SOURCE_FINISH)
    {
        FVM_Result result = fvm_debug_finish_action(context);
        task->enter_source = result == FVM_OK && command == FVM_DEBUG_TASK_SOURCE_FINISH;
        return result == FVM_NOT_FOUND ? FVM_OK : result;
    }
    return FVM_OK;
}


/* EN: Deliver a pause only at this worker's normal rooted checkpoint.
 * RU: Доставлять паузу в штатной контрольной точке самого потока. */
static FVM_Result task_checkpoint(FVM_Context *context, void *state)
{
    FVM_DebugTask *task = static_cast<FVM_DebugTask *>(state);
    FVM_DebugTasks *tasks = task->tasks;
    int pause = 0;
    int closing = 0;
    FVM_Result updated = FVM_OK;
    if (fvm_port_sync_try_lock(tasks->sync))
    {
        closing = tasks->closing;
        pause = task->command == FVM_DEBUG_TASK_PAUSE;
        updated = admit_abc_points(context, *task);
        fvm_port_sync_unlock(tasks->sync);
    }
    if (closing)
    {
        return FVM_ERROR;
    }
    task->pausing = pause != 0;
    return updated == FVM_OK && pause ? fvm_debug_step_action(context) : updated;
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
FVM_DebugTask *fvm_debug_task_attach(FVM_DebugTasks *tasks, FVM_Context *context)
{
    FVM_DebugTask *task;
    FVM_Worker *worker;
    unsigned int slot;
    if (!tasks || fvm_worker_current(context, &worker) != FVM_OK)
    {
        return NULL;
    }
    task = static_cast<FVM_DebugTask *>(calloc(1, sizeof(*task)));
    if (!task)
    {
        return NULL;
    }
    task->tasks = tasks;
    task->worker = worker;
    fvm_port_sync_lock(tasks->sync);
    for (slot = 0; slot < FVM_ASYNC_MAX_TASKS; ++slot)
    {
        if (!tasks->workers[slot])
        {
            break;
        }
    }
    if (!tasks->closing && slot < FVM_ASYNC_MAX_TASKS && tasks->last_id < ULONG_MAX &&
        fvm_debug_install_sources(context, tasks->sources) == FVM_OK &&
        admit_abc_points(context, *task) == FVM_OK &&
        fvm_debug_set_breakpoint_handler(context, task_breakpoint, task) == FVM_OK)
    {
        task->id = ++tasks->last_id;
        task->slot = slot;
        fvm_worker_set_checkpoint(worker, task_checkpoint, task);
        tasks->workers[slot] = task;
    }
    fvm_port_sync_unlock(tasks->sync);
    if (!task->id)
    {
        free(task);
        task = NULL;
    }
    return task;
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
void fvm_debug_task_detach(FVM_DebugTask *task)
{
    FVM_DebugTasks *tasks;
    if (task)
    {
        tasks = task->tasks;
        fvm_worker_set_checkpoint(task->worker, NULL, NULL);
        fvm_port_sync_lock(tasks->sync);
        tasks->workers[task->slot] = NULL;
        fvm_port_sync_unlock(tasks->sync);
        free(task);
    }
}


/* Borrow a record only while the registry latch is held. */
static FVM_DebugTask *find_task(const FVM_DebugTasks *tasks, unsigned long id)
{
    unsigned int i;
    for (i = 0; i < FVM_ASYNC_MAX_TASKS; ++i)
    {
        FVM_DebugTask *task = tasks->workers[i];
        if (task && task->id == id)
        {
            return task;
        }
    }
    return NULL;
}


/* EN: Borrow the mailbox for query while the worker is selected and still held.
 * RU: Заимствовать очередь query, пока выбранный поток удерживает ту же остановку. */
static FVM_DebugWatchMailbox *watch_at(FVM_DebugTasks *tasks, const FVM_DebugWatchQuery *query)
{
    const FVM_DebugTask *task = tasks->selected == query->task ? find_task(tasks, query->task) : NULL;
    return task && !tasks->closing && task->command == FVM_DEBUG_TASK_IDLE &&
        task->stop && task->stop->stop == query->stop ? task->watch : NULL;
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
int fvm_debug_tasks_watch(FVM_DebugTasks *tasks, const FVM_DebugWatchQuery *query, FVM_DebugWatchPage *out)
{
    if (!tasks || !query->task)
    {
        return 0;
    }
    int ok = 0;
    fvm_port_sync_lock(tasks->sync);
    FVM_DebugWatchMailbox *watch = watch_at(tasks, query);
    if (watch && !watch->pending)
    {
        watch->query = *query;
        watch->pending = 1;
        watch->accepted = 0;
        fvm_port_sync_signal_all(tasks->sync);
        for (unsigned int attempt = 0; attempt < 2 && watch && watch->pending; ++attempt)
        {
            fvm_port_sync_wait_ms(tasks->sync, FVM_DEBUG_TASK_CANCEL_WAIT_MS / 2);
            watch = watch_at(tasks, query);
        }
        if (watch && !watch->pending && watch->accepted && watch->query.object == query->object &&
            watch->query.cursor == query->cursor)
        {
            *out = watch->page;
            ok = 1;
        }
        if (watch && !watch->pending)
        {
            watch->query.stop = 0;
        }
    }
    fvm_port_sync_unlock(tasks->sync);
    return ok;
}


/* EN/RU: See debug_watch_mailbox.hpp. / См. debug_watch_mailbox.hpp. */
FVM_WatchExchange fvm_debug_tasks_poll_watch(FVM_DebugTasks *tasks, const FVM_DebugWatchQuery &query,
    FVM_DebugWatchPage &out)
{
    fvm_port_sync_lock(tasks->sync);
    FVM_DebugWatchMailbox *watch = watch_at(tasks, &query);
    const FVM_WatchExchange result = watch ? fvm_debug_watch_exchange(*watch, tasks->sync, query, out) : FVM_WATCH_REFUSED;
    fvm_port_sync_unlock(tasks->sync);
    return result;
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
int fvm_debug_task_select(FVM_DebugTasks *tasks, unsigned long id)
{
    int accepted = 0;
    if (tasks)
    {
        fvm_port_sync_lock(tasks->sync);
        if (!id || find_task(tasks, id))
        {
            tasks->selected = id;
            accepted = 1;
        }
        fvm_port_sync_unlock(tasks->sync);
    }
    return accepted;
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
int fvm_debug_task_command(FVM_DebugTasks *tasks, FVM_DebugTaskCommand command, unsigned long stop,
                                  const unsigned long *expected)
{
    int accepted = -1;
    if (tasks)
    {
        fvm_port_sync_lock(tasks->sync);
        if (expected && *expected != tasks->selected)
        {
            accepted = 0;
        }
        else if (tasks->selected)
        {
            FVM_DebugTask *task = find_task(tasks, tasks->selected);
            accepted = 0;
            if (task && task->command == FVM_DEBUG_TASK_IDLE &&
                ((command == FVM_DEBUG_TASK_PAUSE && !task->stop) ||
                 (command > FVM_DEBUG_TASK_PAUSE && task->stop && task->stop->stop == stop)))
            {
                task->command = command;
                fvm_port_sync_signal_all(tasks->sync);
                accepted = 1;
            }
        }
        fvm_port_sync_unlock(tasks->sync);
    }
    else if (expected && *expected)
    {
        accepted = 0;
    }
    return accepted;
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
void fvm_debug_tasks_group(FVM_DebugTasks *tasks, int pause)
{
    if (!tasks)
    {
        return;
    }
    fvm_port_sync_lock(tasks->sync);
    for (unsigned int i = 0; i < FVM_ASYNC_MAX_TASKS && !tasks->closing; ++i)
    {
        FVM_DebugTask *task = tasks->workers[i];
        if (!task)
        {
            continue;
        }
        if (pause && !task->stop && task->command == FVM_DEBUG_TASK_IDLE)
        {
            task->command = FVM_DEBUG_TASK_PAUSE;
        }
        else if (!pause && task->stop)
        {
            task->command = FVM_DEBUG_TASK_RESUME;
        }
        else if (!pause && task->command == FVM_DEBUG_TASK_PAUSE)
        {
            task->command = FVM_DEBUG_TASK_IDLE;
        }
    }
    fvm_port_sync_signal_all(tasks->sync);
    fvm_port_sync_unlock(tasks->sync);
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
void fvm_debug_tasks_read(FVM_DebugTasks *tasks, FVM_DebugTaskView *view)
{
    const FVM_DebugTask *selected;
    unsigned int i;
    memset(view, 0, sizeof(*view));
    if (!tasks)
    {
        return;
    }
    fvm_port_sync_lock(tasks->sync);
    view->selected = tasks->selected;
    for (i = 0; i < FVM_ASYNC_MAX_TASKS; ++i)
    {
        const FVM_DebugTask *task = tasks->workers[i];
        if (task)
        {
            FVM_DebugTaskRow *row = &view->rows[view->count++];
            row->id = task->id;
            row->state = task->stop ? 's' : task->command == FVM_DEBUG_TASK_PAUSE ? 'p' : 'r';
        }
    }
    selected = tasks->selected ? find_task(tasks, tasks->selected) : NULL;
    if (selected)
    {
        view->live = 1;
        if (selected->stop)
        {
            view->stop = *selected->stop;
            view->unit = selected->unit;
            view->line = selected->line;
            memcpy(view->abc_source, selected->abc_source, sizeof(view->abc_source));
        }
    }
    fvm_port_sync_unlock(tasks->sync);
}

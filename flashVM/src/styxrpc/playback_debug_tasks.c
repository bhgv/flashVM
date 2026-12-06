/* Copyright (c) 2026 bhgv
 * EN: Select AS worker contexts and exchange copied stops with the playback owner.
 * RU: Выбирать рабочие контексты AS и передавать владельцу копии остановок.
 */
#define _POSIX_C_SOURCE 200809L /* Counted snprintf in the C89 build profile. */
#include "playback_internal.h"
#include "../core/worker_context.h"
#include "../standard/async_worker.h"
#include "../../ports/channel_sync.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#define PLAYBACK_TASK_CANCEL_WAIT_MS 50UL /* Check cancellation even while the owner is joining. */

/* All listed workers share one latch for registration, selection and copied stops. */
struct PlaybackTasks
{
    FVM_PortSync *sync;                     /* Held only for native control data. */
    PlaybackTask *workers[FVM_ASYNC_MAX_TASKS]; /* Owned registrations, removed by the workers. */
    unsigned long last_id;                  /* Never recycle IDs during a session. */
    unsigned long last_stop;                /* Unique across timeline and worker stops. */
    unsigned long selected;                 /* Zero for timeline, even a retired selection keeps its ID. */
};

/* No VM or activation pointers cross from the worker into the playback owner. */
struct PlaybackTask
{
    PlaybackTasks *tasks;        /* Borrowed through worker teardown. */
    FVM_Worker *worker;          /* Borrowed on the worker thread for cancellation only. */
    PlaybackDebug *stop;         /* Stack-owned copied snapshot, published under the latch. */
    unsigned long id;            /* Stable identity shown in the selector. */
    unsigned int slot;           /* Registry position reserved until detach. */
    PlaybackTaskCommand command; /* One outstanding pause/resume command. */
};


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
PlaybackTasks *fvm_styxrpc_debug_tasks_create(void)
{
    PlaybackTasks *tasks = calloc(1, sizeof(*tasks));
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


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
void fvm_styxrpc_debug_tasks_destroy(PlaybackTasks *tasks)
{
    if (tasks)
    {
        fvm_port_sync_destroy(tasks->sync);
        free(tasks);
    }
}


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
void fvm_styxrpc_debug_tasks_reset(PlaybackTasks *tasks)
{
    if (tasks)
    {
        fvm_port_sync_lock(tasks->sync);
        tasks->selected = 0;
        fvm_port_sync_unlock(tasks->sync);
    }
}


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
unsigned long fvm_styxrpc_debug_stop_id(PlaybackTasks *tasks)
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
    PlaybackTask *task = state;
    PlaybackTasks *tasks = task->tasks;
    PlaybackDebug copied = {0};
    PlaybackTaskCommand command;
    int cancelled = 0;
    copied.stop = fvm_styxrpc_debug_stop_id(tasks);
    if (!copied.stop || !fvm_styxrpc_debug_capture(&copied, context, point))
    {
        return FVM_ERROR;
    }
    copied.attached = 1;
    copied.stopped = 1;
    fvm_port_sync_lock(tasks->sync);
    task->command = PLAYBACK_TASK_IDLE;
    task->stop = &copied;
    while (task->command == PLAYBACK_TASK_IDLE)
    {
        if (fvm_worker_stop_requested(task->worker, &cancelled) != FVM_OK || cancelled ||
            !fvm_port_sync_wait_ms(tasks->sync, PLAYBACK_TASK_CANCEL_WAIT_MS))
        {
            break;
        }
    }
    command = task->command;
    task->command = PLAYBACK_TASK_IDLE;
    task->stop = NULL;
    fvm_port_sync_unlock(tasks->sync);
    if (command == PLAYBACK_TASK_IDLE ||
        fvm_worker_stop_requested(task->worker, &cancelled) != FVM_OK || cancelled)
    {
        return FVM_ERROR;
    }
    if (command == PLAYBACK_TASK_STEP)
    {
        return fvm_debug_step_action(context);
    }
    if (command == PLAYBACK_TASK_NEXT)
    {
        return fvm_debug_next_action(context);
    }
    return FVM_OK;
}


/* EN: Deliver a pause only at this worker's normal rooted checkpoint.
 * RU: Доставлять паузу в штатной контрольной точке самого потока. */
static FVM_Result task_checkpoint(FVM_Context *context, void *state)
{
    PlaybackTask *task = state;
    PlaybackTasks *tasks = task->tasks;
    int pause = 0;
    if (fvm_port_sync_try_lock(tasks->sync))
    {
        pause = task->command == PLAYBACK_TASK_PAUSE;
        fvm_port_sync_unlock(tasks->sync);
    }
    return pause ? fvm_debug_step_action(context) : FVM_OK;
}


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
PlaybackTask *fvm_styxrpc_debug_task_attach(PlaybackTasks *tasks, FVM_Context *context)
{
    PlaybackTask *task;
    FVM_Worker *worker;
    unsigned int slot;
    if (!tasks || fvm_worker_current(context, &worker) != FVM_OK)
    {
        return NULL;
    }
    task = calloc(1, sizeof(*task));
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
    if (slot < FVM_ASYNC_MAX_TASKS && tasks->last_id < ULONG_MAX &&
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


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
void fvm_styxrpc_debug_task_detach(PlaybackTask *task)
{
    PlaybackTasks *tasks;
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
static PlaybackTask *find_task(const PlaybackTasks *tasks, unsigned long id)
{
    unsigned int i;
    for (i = 0; i < FVM_ASYNC_MAX_TASKS; ++i)
    {
        PlaybackTask *task = tasks->workers[i];
        if (task && task->id == id)
        {
            return task;
        }
    }
    return NULL;
}


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
int fvm_styxrpc_debug_task_select(PlaybackTasks *tasks, unsigned long id)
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


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
int fvm_styxrpc_debug_task_command(PlaybackTasks *tasks, PlaybackTaskCommand command, unsigned long stop,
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
            PlaybackTask *task = find_task(tasks, tasks->selected);
            accepted = 0;
            if (task && task->command == PLAYBACK_TASK_IDLE &&
                ((command == PLAYBACK_TASK_PAUSE && !task->stop) ||
                 (command > PLAYBACK_TASK_PAUSE && task->stop && task->stop->stop == stop)))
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


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
size_t fvm_styxrpc_debug_tasks_sample(FVM_StyxRpcPlayback *playback, char *bytes, size_t capacity)
{
    PlaybackTasks *tasks = playback->debug_tasks;
    size_t used = 0;
    int count;
    unsigned int i;
    if (!tasks || !playback->debug.attached)
    {
        return fvm_styxrpc_debug_sample(&playback->debug, bytes, capacity);
    }
    fvm_port_sync_lock(tasks->sync);
    count = snprintf(bytes, capacity, "debug.target=%lu\ndebug.task=0 %c\n",
        tasks->selected, playback->debug.stopped ? 's' : playback->state == PLAYBACK_RUNNING ? 'r' : 'p');
    if (count < 0 || (size_t)count >= capacity)
    {
        fvm_port_sync_unlock(tasks->sync);
        return 0;
    }
    used = (size_t)count;
    for (i = 0; i < FVM_ASYNC_MAX_TASKS; ++i)
    {
        const PlaybackTask *task = tasks->workers[i];
        if (task)
        {
            count = snprintf(bytes + used, capacity - used, "debug.task=%lu %c\n", task->id,
                task->stop ? 's' : task->command == PLAYBACK_TASK_PAUSE ? 'p' : 'r');
            if (count < 0 || (size_t)count >= capacity - used)
            {
                break;
            }
            used += (size_t)count;
        }
    }
    if (!tasks->selected)
    {
        used += fvm_styxrpc_debug_sample(&playback->debug, bytes + used, capacity - used);
    }
    else
    {
        const PlaybackTask *task = find_task(tasks, tasks->selected);
        if (task && task->stop)
        {
            used += fvm_styxrpc_debug_sample(task->stop, bytes + used, capacity - used);
        }
        else
        {
            count = snprintf(bytes + used, capacity - used, "debug.state=%s\n", task ? "armed" : "gone");
            if (count >= 0 && (size_t)count < capacity - used)
            {
                used += (size_t)count;
            }
        }
    }
    fvm_port_sync_unlock(tasks->sync);
    return used;
}

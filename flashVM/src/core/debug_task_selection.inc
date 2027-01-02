/* Copyright (c) 2027 bhgv
 * EN: Native selected task commands and copied registry state.
 * RU: Нативные команды выбранной задачи и копия реестра.
 * Included by debug_tasks.cpp; owns no separate state.
 */

/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
int fvm_debug_task_select(FVM_DebugTasks *tasks, unsigned long id)
{
    int accepted = 0;
    if (tasks)
    {
        fvm_port_sync_lock(tasks->sync);
        if (!id || find_task(tasks, id))
        {
            if (tasks->selected != id)
            {
                tasks->selected = id;
                fvm_port_sync_signal_all(tasks->sync);
                notice_change(tasks);
            }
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
                fvm_worker_wake_control(task->worker);
                fvm_port_sync_signal_all(tasks->sync);
                notice_change(tasks);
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
    bool changed = false;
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
            fvm_worker_wake_control(task->worker);
            changed = true;
        }
        else if (!pause && task->stop)
        {
            task->command = FVM_DEBUG_TASK_RESUME;
            fvm_worker_wake_control(task->worker);
            changed = true;
        }
        else if (!pause && task->command == FVM_DEBUG_TASK_PAUSE)
        {
            task->command = FVM_DEBUG_TASK_IDLE;
            changed = true;
        }
    }
    if (changed)
    {
        fvm_port_sync_signal_all(tasks->sync);
        notice_change(tasks);
    }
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

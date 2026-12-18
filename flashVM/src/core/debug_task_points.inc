/* Copyright (c) 2026 bhgv
 * EN: Publish native source and point snapshots to independent debugger owners.
 * RU: Публиковать нативные карты исходников и точек отдельным владельцам отладки.
 */

/* EN: Replace the catalog available to newly created workers, optionally resetting the session.
 * RU: Заменить каталог для новых потоков, при запросе сбросить состояние сеанса. */
static void set_sources(FVM_DebugTasks *tasks, const FVM_Context *owner, bool reset)
{
    if (tasks)
    {
        FVM_DebugSourceSet *data = fvm_debug_retain_sources(owner);
        fvm_port_sync_lock(tasks->sync);
        FVM_DebugSourceSet *old = tasks->sources;
        tasks->sources = data;
        if (reset)
        {
            delete tasks->abc_points;
            tasks->abc_points = NULL;
            ++tasks->abc_revision;
            tasks->closing = false;
            tasks->selected = 0;
        }
        fvm_port_sync_unlock(tasks->sync);
        fvm_debug_release_sources(old);
    }
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
void fvm_debug_tasks_set_sources(FVM_DebugTasks *tasks, const FVM_Context *owner)
{
    set_sources(tasks, owner, true);
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
void fvm_debug_tasks_refresh_sources(FVM_DebugTasks *tasks, const FVM_Context *owner)
{
    set_sources(tasks, owner, false);
}


/* EN: Admit a copied point table on this worker only while the registry is held.
 * RU: Принять копию таблицы у владельца потока под замком реестра. */
static FVM_Result admit_abc_points(FVM_Context *context, FVM_DebugTask &task)
{
    FVM_DebugTasks &tasks = *task.tasks;
    if (task.abc_revision != tasks.abc_revision)
    {
        try
        {
            FVM_AbcDebugPoints next;
            if (tasks.abc_points)
            {
                next = *tasks.abc_points;
            }
            context->execution_mode.abc_source_points.swap(next);
            task.abc_revision = tasks.abc_revision;
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    return FVM_OK;
}


/* EN/RU: See debug_tasks.h. / См. debug_tasks.h. */
FVM_Result fvm_debug_tasks_abc_point(FVM_DebugTasks *tasks, FVM_Context *context, const char *path,
    unsigned long line, int enabled, const char *condition, size_t size)
{
    if (!context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_AbcDebugPoints &current = context->execution_mode.abc_source_points;
    if (!tasks)
    {
        return fvm_debug_abc_points_put(context, current, path, line, enabled, condition, size);
    }
    try
    {
        FVM_AbcDebugPoints next(current);
        const FVM_Result result = fvm_debug_abc_points_put(context, next, path, line, enabled, condition, size);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_AbcDebugPoints *copy = new FVM_AbcDebugPoints(next);
        fvm_port_sync_lock(tasks->sync);
        FVM_AbcDebugPoints *old = tasks->abc_points;
        tasks->abc_points = copy;
        ++tasks->abc_revision;
        fvm_port_sync_unlock(tasks->sync);
        current.swap(next);
        delete old;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}

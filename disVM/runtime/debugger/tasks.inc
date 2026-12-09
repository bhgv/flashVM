/* Copyright (c) 2026 bhgv
 * EN: Copy Dis resident identities and run states for one supervisor.
 * RU: Копировать идентификаторы и состояния задач одного супервизора Dis.
 */

#define DEBUG_TASK_ROWS 64 /* Keep a complete bounded row set within one IDE message. */


/* EN: Copy one resident state with its wake lock held. No managed memory is read.
 * RU: Копировать состояние задачи под её блокировкой wake. Без чтения кучи. */
static char task_state(DebugTarget *target)
{
    fvm_port_sync_lock(target->wake);
    char state = 'r';
    if (target->requested)
    {
        state = target->native_ready ? 's' : 'p';
    }
    else if (target->step_after)
    {
        state = 't';
    }
    fvm_port_sync_unlock(target->wake);
    return state;
}


/* EN: Copy up to 64 rows, reserving room for selected. Counts cover the full registry.
 * Caller holds the registry lock. Each row is sampled under the resident's own lock.
 * RU: Копировать до 64 строк с местом под selected. Счётчики охватывают реестр.
 * Вызывающий держит блокировку реестра. Строки снимаются под блокировками задач. */
static void debug_tasks(const char *key, int selected, char *output, size_t capacity)
{
    char rows[DEBUG_TASK_ROWS * 14 + 1] = "";
    size_t used = 0;
    unsigned shown = 0;
    size_t total = 0;
    size_t busy = 0;
    int first = 0;
    for (DebugTarget *target = dvm_debug_service.targets; target; target = target->next)
    {
        if (key && strcmp(target->local_key, key))
        {
            continue;
        }
        int pid = target->pid;
        char state = task_state(target);
        if (!first || pid < first)
        {
            first = pid;
        }
        ++total;
        if (state != 'r')
        {
            ++busy;
        }
        if (shown < DEBUG_TASK_ROWS && (shown < DEBUG_TASK_ROWS - 1 || !selected || pid == selected))
        {
            used += (size_t)snprintf(rows + used, sizeof(rows) - used, "%d:%c;", pid, state);
            ++shown;
        }
        if (pid == selected)
        {
            selected = 0;
        }
    }
    snprintf(output, capacity, "{\"ok\":true,\"tasks\":\"%s\",\"first\":%d,\"busy\":%zu,\"partial\":%s}\n",
        rows, first, busy, shown < total ? "true" : "false");
}

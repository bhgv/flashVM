/* Copyright (c) 2026 bhgv
 * EN: Restrict in-VM clients to their own debug runs.
 * RU: Ограничить внутрипроцессных клиентов собственными отладочными запусками.
 */


/* EN: Expose resident and source inspection/control to a local session only.
 * RU: Разрешить локальному сеансу только просмотр и управление своими задачами. */
static int local_control_allowed(const char *command)
{
    static const char *const names[] = {"status", "tasks", "list", "catalog", "catalog-sbl",
        "pause", "continue", "step", "next", "finish", "terminate", "backtrace", "locals",
        "watch", "watch-page", "watch-edit", "break", "break-if", "clear", "object"};
    for (unsigned index = 0; index < sizeof(names) / sizeof(*names); index++)
    {
        if (!strcmp(command, names[index]))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Release paused members of the matching local run and request termination
 * at their next native boundary before discarding the copied catalog.
 * RU: Освободить остановленные задачи своего запуска и запросить их завершение
 * на ближайшей нативной границе, затем освободить каталог. */
static void stop_local_job(const char *key)
{
    fvm_port_sync_lock(dvm_debug_service.lock);
    for (DebugTarget *target = dvm_debug_service.targets; target; target = target->next)
    {
        if (!strcmp(target->local_key, key))
        {
            fvm_port_sync_lock(target->wake);
            target->requested = 0;
            target->terminate = 1;
            fvm_port_sync_signal_all(target->wake);
            fvm_port_sync_unlock(target->wake);
            dvm_managed_workers_debug_wake(target->pid);
            dvm_runtime_request_guest_cancel(target->pid);
        }
    }
    fvm_port_sync_unlock(dvm_debug_service.lock);
    dvm_debug_local_events_close(key);
    dvm_debug_local_module_drop(key);
}

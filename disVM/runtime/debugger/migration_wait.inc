/* Copyright (c) 2026 bhgv
 * EN: Opt-in native waits that yield to a requested migration boundary.
 * RU: Нативные ожидания с явным разрешением уступать при переносе.
 */


/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_debug_migration_interruptible(DVM_Cancel *cancel)
{
    if (!current || !dvm_migration_source_enabled || !cancel)
    {
        return;
    }
    fvm_port_sync_lock(current->wake);
    current->migration_interrupt = cancel;
    int requested = current->migration_requested && !dvm_cancel_requested(cancel);
    current->migration_interrupted = requested;
    fvm_port_sync_unlock(current->wake);
    if (requested)
    {
        dvm_cancel_request(cancel);
    }
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
int dvm_debug_migration_interrupted(DVM_Cancel *cancel)
{
    if (!current || !cancel)
    {
        return 0;
    }
    int interrupted = 0;
    fvm_port_sync_lock(current->wake);
    if (current->migration_interrupt == cancel)
    {
        interrupted = current->migration_interrupted;
        current->migration_interrupt = NULL;
        current->migration_interrupted = 0;
    }
    fvm_port_sync_unlock(current->wake);
    return interrupted;
}

/* Copyright (c) 2027 bhgv
 * EN: Cancellable worker control waits using the native lifecycle condition.
 * RU: Отменяемые ожидания управления через нативное условие worker.
 * Included by worker_c.c. / Включается в worker_c.c.
 */


/* EN/RU: See worker_context.h. / См. worker_context.h. */
void fvm_worker_wait_control(FVM_Worker *worker, FVM_PortSync *gate)
{
    fvm_port_sync_lock(worker->sync);
    fvm_port_sync_unlock(gate);
    if (!fvm_worker_cancelled(worker))
    {
        fvm_port_sync_wait(worker->sync);
    }
    fvm_port_sync_unlock(worker->sync);
    fvm_port_sync_lock(gate);
}


/* EN/RU: See worker_context.h. / См. worker_context.h. */
void fvm_worker_wake_control(FVM_Worker *worker)
{
    fvm_port_sync_lock(worker->sync);
    fvm_port_sync_signal_all(worker->sync);
    fvm_port_sync_unlock(worker->sync);
}

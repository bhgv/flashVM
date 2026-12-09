/* Copyright (c) 2026 bhgv
 * EN: Owner-only debug stops preserve the original TLS/native continuation.
 * RU: Debug stops только owner сохраняют original TLS/native continuation.
 */


/* [GC:] EN: Park a claimed source via audited native release; no register reload.
 * A guarded/nonreleasable continuation refuses rather than waiting while ACTIVE.
 * RU: Припарковать claimed source через audited native release; без REG reload.
 * Guarded/nonreleasable continuation отказывает, не ожидая в ACTIVE. */
static int runtime_debug_park(void)
{
    int released = dvm_runtime_gc_native_try_leave();
    if (released != 1)
    {
        fprintf(stderr, "disvm: debug stop refused at unreleasable continuation\n");
        return 0;
    }
    dvm_runtime_gc_native_enter(released);
    return 1;
}


/* [GC:] EN: Publish exact pre-execution opcode, then service pause/termination.
 * Only called from checked C/JIT instruction admission; no PC-1 reconstruction.
 * RU: Публиковать точный pre-execution opcode, обслужить pause/termination.
 * Только checked C/JIT instruction admission; без PC-1 reconstruction. */
static void runtime_debug_instruction(void)
{
    DVM_DiagnosticLocation location;
    Prog *process = currun();
    DVM_RuntimeProcess *resident = (DVM_RuntimeProcess *)process;
    if (!dvm_debug_bind(process->pid, resident->migration_job, resident->local_debug_key, resident->local_debug_entry))
    {
        error(exNomem);
    }
    dvm_diagnostic_location_capture(&location, DVM_R.M, DVM_R.PC);
    if ((location.flags & DVM_LOCATION_VALID) && location.next_pc < location.nprog)
    {
        dvm_debug_instruction(&DVM_R, DVM_R.PC, &location);
    }
    if (dvm_debug_requested())
    {
        runtime_debug_park();
    }
    dvm_debug_instruction_enter();
    if (dvm_debug_terminated())
    {
        __atomic_fetch_or(&currun()->flags, Pkilled, __ATOMIC_RELEASE);
        dvm_runtime_termination_checkpoint(currun());
    }
}


/* [GC:] EN: Stop before handler/unwind while keeping the source's original error,
 * exval, native call frame and TLS REG. Return1 only after actual retained stop.
 * RU: Остановиться до handler/unwind с original error/exval/native frame/TLS REG.
 * Вернуть1 только после настоящего retained stop. */
static int runtime_debug_fault(Prog *process)
{
    DVM_NativeContext *context = dvm_native_context_current();
    int retained;
    DVM_RuntimeProcess *resident = (DVM_RuntimeProcess *)process;
    if ((!dvm_debug_enabled && !resident->local_debug_key[0]) || !owner_error()[0] ||
        (__atomic_load_n(&process->flags, __ATOMIC_ACQUIRE) & Pkilled))
    {
        return 0;
    }
    if (!dvm_debug_bind(process->pid, resident->migration_job, resident->local_debug_key, resident->local_debug_entry) ||
        !dvm_native_context_set_process(context, process))
    {
        return 0;
    }
    dvm_debug_fault(owner_error());
    retained = runtime_debug_park();
    if (!retained)
    {
        dvm_debug_stop_refused();
    }
    dvm_native_context_set_process(context, NULL);
    if (dvm_debug_terminated())
    {
        owner_error()[0] = 0;
    }
    return retained;
}


/* [GC:] EN: Park the idle owner's publication. Reconsider permits a subsequent
 * migration request to return to the native scheduler without dispatching Dis.
 * RU: Удержать публикацию простаивающего владельца. reconsider разрешает
 * последующему запросу переноса вернуться к планировщику без выполнения Dis. */
static int runtime_debug_idle_pause(Prog *process, int reconsider)
{
    process->R = DVM_R;
    if (!dvm_managed_workers_debug_leave())
    {
        error("cannot publish idle debug continuation");
    }
    dvm_debug_native_publish(process, &DVM_R);
    int retry = dvm_debug_idle_gate(process, reconsider);
    dvm_managed_workers_debug_enter();
    return retry;
}


/* [GC:] EN: Service a pause or the migration of an unclaimed resident wait.
 * The following normal instruction hook will acknowledge a retried wait.
 * RU: Обслужить паузу или перенос незахваченного ожидания резидента.
 * Повтор ожидания подтвердит штатный шлюз перед инструкцией. */
static void runtime_debug_idle(Prog *process)
{
    DVM_RuntimeProcess *resident = (DVM_RuntimeProcess *)process;
    if (!process || (!dvm_debug_enabled && !resident->local_debug_key[0]) ||
        !dvm_native_execution()->resident_registers_valid ||
        dvm_runqueue_is_ready(process))
    {
        return;
    }
    if (!dvm_debug_bind(process->pid, resident->migration_job, resident->local_debug_key, resident->local_debug_entry))
    {
        error(exNomem);
    }
    if (dvm_debug_requested() && !runtime_migration_wait(process) && !dvm_runqueue_is_ready(process))
    {
        if (runtime_debug_idle_pause(process, 1) && !runtime_migration_wait(process) &&
            !dvm_runqueue_is_ready(process))
        {
            runtime_debug_idle_pause(process, 0);
        }
    }
    if (dvm_debug_terminated())
    {
        __atomic_fetch_or(&process->flags, Pkilled, __ATOMIC_RELEASE);
        wake_for_termination(process);
    }
}

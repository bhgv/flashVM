/* Copyright (c) 2026 bhgv
 * EN: Permanent resident dispatch, errors and process retirement; included once by main.c.
 * RU: Исполнение постоянных процессов, ошибки и завершение; однократно подключается из main.c.
 */

/* EN: Identify a cancelled read in the IDE after runtime-wide wait retirement.
 * The borrowed message may include a Limbo channel prefix. Cancellation
 * while the session is live still goes through ordinary error handling.
 * RU: Распознать отмену чтения при завершении ожиданий IDE. Сообщение может
 * содержать префикс канала Limbo. При живой сессии действует штатная диагностика. */
static int retiring_ide_read(const char *message)
{
    const char *reason;
    int stopping;
    if (!dvm_script_ide_trace_enabled())
    {
        return 0;
    }
    reason = strrchr(message, ':');
    reason = reason && reason[1] == ' ' ? reason + 2 : message;
    if (strcmp(reason, "native input cancelled") &&
        strcmp(reason, "native input cancelled after partial progress"))
    {
        return 0;
    }
    fvm_port_sync_lock(channel_queue_mutex);
    stopping = native_waits_stopping;
    fvm_port_sync_unlock(channel_queue_mutex);
    return stopping;
}


/* EN: Execute on the permanent resident owner. Scheduler metadata has its own
 * locks; this is not exclusive mutator admission. Return a managed status or -1
 * after retiring a failed claim. Live registers stay on this OS thread; saved
 * process registers are publications, not the source for resuming an owner.
 * RU: Выполнить работу на постоянном владельце процесса. Данные планировщика
 * защищены собственными замками, а не эксклюзивным допуском mutator. Вернуть
 * статус либо -1 после ошибки. Рабочие регистры остаются на этом OS-потоке;
 * сохранённые регистры служат публикацией и не используются для возобновления.
 */
static int runtime_dispatch_turn(void)
{
    DVM_NativeContext *context = dvm_native_context_current();
    Prog *process;
    int cancelled = gc_worker && dispatch_guest_cancellations();

    if (native_spawn)
    {
        Prog *guest = dvm_managed_workers_guest();
        guest = guest ? guest : initial_guest;
        if (guest && ((DVM_RuntimeProcess *)guest)->migration_group)
        {
            DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)guest;
            int admission = dvm_migration_activation_state(owner->migration_group);
            if (!admission)
            {
                return DVM_MANAGED_TURN_IDLE;
            }
            if (admission < 0)
            {
                __atomic_fetch_or(&guest->flags, Pkilled, __ATOMIC_RELEASE);
            }
            else if (!dvm_migration_replay_ready(owner->migration_group, owner->migration_wait_rank))
            {
                return DVM_MANAGED_TURN_IDLE;
            }
        }
        runtime_debug_idle(guest);
        cancelled |= consume_channel_message(guest);
        cancelled |= consume_child_reply(guest);
        dvm_managed_workers_finish_reply(guest);
        cancelled |= consume_process_wait_requests(guest);
        cancelled |= cancel_remote_channel_wait(guest);
        cancelled |= poll_mixed_alt(guest);
        fvm_port_sync_lock(channel_queue_mutex);
        process = dvm_runqueue_select_guest(guest);
        fvm_port_sync_unlock(channel_queue_mutex);
    }
    else
    {
        process = dvm_runqueue_head();
    }
    if (!process)
    {
        dvm_runtime_mixed_alt_probe_end();
        return cancelled ? DVM_MANAGED_TURN_MAINTENANCE : DVM_MANAGED_TURN_IDLE;
    }
    if (!native_spawn && dvm_native_execution()->progress_epoch != progress_epoch)
    {
        dvm_native_execution()->idle_slices = 0;
        dvm_native_execution()->progress_epoch = progress_epoch;
    }
    /* EN: The legacy slice watchdog does not bound a resident's lifetime or
     * contention retries. Explicit instruction limits are checked separately.
     * RU: Счётчик старых тактов не ограничивает жизнь закреплённого потока
     * или ожидание блокировки. Явный лимит инструкций проверяется отдельно. */
    if (!native_spawn && !dvm_runtime_instruction_limit && ++dvm_native_execution()->idle_slices > 100000)
    {
        fprintf(stderr, "disvm: execution budget exceeded\n");
        return -1;
    }
    if (!dvm_runqueue_claim(process))
    {
        error("cannot publish active Dis process in TLS owner");
    }
    if (native_spawn && __atomic_exchange_n(&((DVM_RuntimeProcess *)process)->table_cancel_pc, 0, __ATOMIC_ACQUIRE))
    {
        if (dvm_native_execution()->resident_registers_valid)
        {
            DVM_R.PC++;
            process->R.PC = DVM_R.PC;
        }
        else
        {
            process->R.PC++;
        }
    }
    up->prog = process;
    if (!dvm_process_environment_bind(process))
    {
        error("invalid managed process environment");
    }
    dvm_resident_location_clear();
    dvm_native_execution()->instruction_boundary_error = 0;
    if (waserror())
    {
        dvm_migration_replay_done(process);
        dvm_runtime_mixed_alt_probe_end();
        dvm_jit_native_error(owner_error());
        dvm_native_execution()->resident_registers_valid = 0;
        dvm_native_execution()->arithmetic_retry_opcode = 0;
        ((DVM_RuntimeProcess *)process)->arithmetic_retries = 0;
        process->R = DVM_R;
        dvm_native_context_set_process(context, nil);
        dvm_bigtable_abort(process);
        if ((__atomic_load_n(&process->flags, __ATOMIC_ACQUIRE) & Pkilled) &&
            (native_spawn ? dvm_runqueue_is_ready(process) : dvm_runqueue_head() == process))
        {
            owner_error()[0] = 0;
        }
        const int retiring_read = retiring_ide_read(owner_error());
        int debug_retained = !retiring_read && runtime_debug_fault(process);
        int handled = 0;
        int script_failure = 0;
        if (owner_error()[0] && !dvm_native_execution()->instruction_boundary_error)
        {
            if (!dvm_native_context_set_process(context, process))
            {
                abort();
            }
            handled = handler(owner_error());
            if (retiring_read && !handled)
            {
                owner_error()[0] = 0;
            }
            else
            {
                script_failure = dvm_script_report();
            }
            if (!dvm_native_context_set_process(context, nil))
            {
                abort();
            }
        }
        if (handled)
        { /* The handler already installed its target and frame in TLS. */
            Prog *resident = native_spawn ? dvm_managed_workers_guest() : nil;
            dvm_native_execution()->resident_registers_valid =
                native_spawn && process == (resident ? resident : initial_guest);
            owner_error()[0] = 0;
            runtime_capture_debug_location();
            if (!dvm_runqueue_finish(process))
            {
                error("cannot finish handled dispatch");
            }
            dvm_process_environment_release(process);
            up->prog = nil;
            return 1;
        }
        if (debug_retained)
        {
            if (owner_error()[0])
            {
                dvm_debug_unhandled();
            }
            /* Continue propagates a caught throw; an unhandled throw retires only
             * this source after debugger release, instead of failing all workers. */
            owner_error()[0] = 0;
        }
        dvm_proxyhost_retire();
        DVM_RuntimeProcess *launch = (DVM_RuntimeProcess *)process;
        int killed = __atomic_load_n(&process->flags, __ATOMIC_ACQUIRE) & Pkilled;
        int parent_stop = launch->migration_group && __atomic_load_n(&launch->exit_from_parent, __ATOMIC_RELAXED);
        int failed_launch = launch->report_launch_exit &&
            !__atomic_load_n(&launch->migration_departed, __ATOMIC_ACQUIRE) &&
            (owner_error()[0] || (killed && !parent_stop));
        char child_status[ERRMAX];
        snprintf(child_status, sizeof(child_status), "%s", owner_error()[0] ? owner_error() : killed ? "killed" : "");
        if (owner_error()[0] && !launch->report_launch_exit && !launch->child_exit && !script_failure)
        {
            const char *path;
            long pc;
            runtime_error_location(&path, &pc);
            fprintf(stderr, "Dis process %d module %s pc %ld: %s\n", process->pid, path, pc, owner_error());
            if (!dvm_runqueue_finish(process))
            {
                error("cannot finish failed dispatch");
            }
            dvm_process_environment_release(process);
            inspect_release(); /* [GC:] The per-process guard terminates here without reaching the outer guard. */
            up->prog = nil;
            return -1;
        }
        if (dvm_runqueue_owner(process) || ((DVM_RuntimeProcess *)process)->channel_claimed ||
            !dvm_runqueue_begin_retire(process))
        {
            error("cannot retire a process with a live native or channel claim");
        }
        if (native_spawn)
        {
            __atomic_fetch_add(&resident_retirements, 1, __ATOMIC_RELEASE);
        }
        if (!dvm_runqueue_finish(process))
        {
            error("cannot finish exiting dispatch");
        }
        dvm_process_environment_release(process);
        /* EN: Parent killwait reads state under this queue/registry guard.
         * Publish Pexiting under the same guard before withdrawing its root.
         * RU: Родительский killwait читает state под этим шлюзом очереди/реестра.
         * Опубликовать Pexiting под тем же шлюзом до снятия корня. */
        fvm_port_sync_lock(channel_queue_mutex);
        if (!dvm_runqueue_pop_expected(process, Pexiting))
        {
            fvm_port_sync_unlock(channel_queue_mutex);
            error("invalid runnable process removal");
        }
        int removed = dvm_runtime_process_root_remove(process);
        fvm_port_sync_unlock(channel_queue_mutex);
        if (!removed)
        {
            error("retiring process lost its GC root");
        }
        /* Withdraw this root set before running any frame or module destructor. */
        dvm_native_context_set_process(context, nil);
        destroystack(&process->R);
        destroy(process->R.M);
        up->prog = nil;
        destroy(process->exval);
        free(process->exstr);
        {
            DVM_RuntimeProcess *retired = (DVM_RuntimeProcess *)process;
            int parent_pid = retired->exit_notify_parent ? retired->parent_pid : 0;
            int child_pid = process->pid;
            DVM_OwnerMessage *reply = retired->retirement_reply;
            DVM_ChildExit *completion = retired->child_exit;
            retired->child_exit = NULL;
            retired->retirement_reply = NULL;
            if (process == initial_guest)
            {
                initial_guest = NULL;
            }
            if (native_spawn)
            {
                dvm_managed_workers_guest_retired(child_pid);
            }
#ifdef DVM_TERMINAL_LAUNCH
            dvm_live_modules_primary_exit(child_pid);
#endif
            if (retired->report_launch_exit)
            {
                retired->report_launch_exit(retired->report_launch_state, failed_launch);
            }
            drop_guest_messages(process);
            dvm_jit_signal_thread_stop();
            dvm_debug_retire();
            dvm_process_environment_destroy(process);
            free(process);
            __atomic_fetch_sub(&live, 1, __ATOMIC_RELAXED);
            publish_child_exit(parent_pid, child_pid, reply);
            dvm_child_wait_report(completion, child_pid, child_status);
            if (native_spawn)
            {
                __atomic_fetch_sub(&resident_retirements, 1, __ATOMIC_RELEASE);
                dvm_managed_workers_wake();
            }
        }
    }
    else
    {
        DVM_RuntimeProcess *launch = (DVM_RuntimeProcess *)process;
        if (launch->report_launch_start)
        {
            void (*started)(void *, int) = launch->report_launch_start;
            launch->report_launch_start = NULL;
            started(launch->report_launch_state, process->pid);
        }
        if (__atomic_load_n(&process->flags, __ATOMIC_ACQUIRE) & Pkilled)
        { /* A resident with live registers already owns its unwind state. */
            if (!dvm_native_execution()->resident_registers_valid)
            {
                DVM_R = process->R;
            }
            dvm_runtime_termination_checkpoint(process);
        }
        xec(process);
        dvm_runtime_mixed_alt_probe_end();
        runtime_capture_debug_location();
        dvm_runtime_termination_checkpoint(process);
        /* The controller's initial Prog is also bound to its thread.
         * Channel and child-wait completions keep the live TLS registers. */
        int valid_registers = 0;
        if (native_spawn)
        {
            /* EN: A table peer can publish readiness under the table scheduler
             * mutex while this owner finishes its parked dispatch. Sample only
             * the atomic scalar; no channel fields or saved registers are read.
             * RU: Партнёр таблицы публикует готовность под mutex таблиц, пока
             * владелец заканчивает припаркованный шаг. Читать атомарный скаляр,
             * без доступа к полям канала или сохранённым регистрам. */
            int state = dvm_runqueue_observed_state(process);
            valid_registers = state == Pready || state == Psend || state == Precv || state == Palt ||
                              state == DVM_CHILD_EXIT_WAIT || state == DVM_TABLE_WAIT;
        }
        dvm_native_execution()->resident_registers_valid = valid_registers;
        if (!dvm_runqueue_finish(process))
        {
            error("cannot finish completed dispatch");
        }
        dvm_process_environment_release(process);
        dvm_native_context_set_process(context, nil);
        up->prog = nil;
        poperror();
        if ((__atomic_load_n(&process->flags, __ATOMIC_ACQUIRE) & Pkilled) &&
            (native_spawn ? !dvm_runqueue_is_ready(process) : dvm_runqueue_head() != process))
        {
            wake_for_termination(process);
        }
        if (!native_spawn && dvm_runqueue_head() == process)
        {
            if (!dvm_runqueue_pop_expected(process, Pready))
            {
                error("invalid runnable process rotation");
            }
            addrun(process);
        }
    }
    if (dvm_runtime_process_roots() && gc_worker && !dvm_runtime_gc_request())
    {
        error("native collector failed");
    }
    if (dvm_runtime_process_roots() && !gc_worker)
    {
        rungc(dvm_runtime_process_roots());
    }
    return 1;
}

/* Copyright (c) 2026 bhgv
 * EN: Owner-local debug publications and native reentry gates; no managed ownership transfer.
 * RU: Debug publications своего owner и native reentry gates; без передачи managed ownership.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "internal.h"
#include "frames.h"
#include "migration_source.h"
#include "managed_owner.h"
#include "symbols.h"
#include "vfs/cancel.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/random.h>
#include <errno.h>
#include <limits.h>

int dvm_debug_enabled;                /* Immutable during VM owner lifetime. */
DebugService dvm_debug_service;       /* Native registry, initialized before VM startup. */
static __thread DebugTarget *current; /* Permanent source owner only; never migrates. */

#include "step_checks.inc"
#include "check_return.inc"
#include "check_points.inc"


/* EN: Generate 128 random session bits before startup; zero on OS entropy failure.
 * RU: Создать 128 random session bits до startup; ноль при отказе OS entropy. */
int dvm_debug_session_init(void)
{
    return dvm_debug_local_key(dvm_debug_service.session);
}


/* EN/RU: See debugger.h. / См. debugger.h. */
int dvm_debug_local_key(char key[33])
{
    unsigned char bytes[16];
    size_t used = 0;
    while (used < sizeof(bytes))
    {
        ssize_t count = getrandom(bytes + used, sizeof(bytes) - used, 0);
        if (count < 0 && errno == EINTR)
        {
            continue;
        }
        if (count <= 0)
        {
            return 0;
        }
        used += (size_t)count;
    }
    for (used = 0; used < sizeof(bytes); used++)
    {
        snprintf(key + used * 2, 3, "%02x", bytes[used]);
    }
    return 1;
}


/* EN: Bind this OS owner once to pid. Allocate native storage; return0 on failure.
 * RU: Привязать OS owner к pid один раз. Native storage; вернуть0 при отказе. */
int dvm_debug_bind(int pid, int migration_job, const char *key, int entry)
{
    DebugTarget *target;
    if (!dvm_debug_enabled && !key[0])
    {
        return 1;
    }
    if (current)
    {
        return current->pid == pid;
    }
    target = calloc(1, sizeof(*target));
    if (!target)
    {
        return 0;
    }
    target->wake = fvm_port_sync_create();
    if (!target->wake)
    {
        free(target);
        return 0;
    }
    target->pid = pid;
    target->migration_job = migration_job;
    target->last_engine = -1;
    memcpy(target->local_key, key, sizeof(target->local_key));
    target->entry_pending = entry && key[0];
    target->requested = (entry && !key[0]) || dvm_debug_reload_initial_stop(pid);
    fvm_port_sync_lock(dvm_debug_service.lock);
    target->next = dvm_debug_service.targets;
    dvm_debug_service.targets = target;
    fvm_port_sync_unlock(dvm_debug_service.lock);
    current = target;
    __atomic_fetch_add(&dvm_debug_service.made, 1, __ATOMIC_RELAXED);
    dvm_debug_notice_key(current->local_key);
    return 1;
}


/* EN: Remove this source card before process retirement; registry pins all readers.
 * RU: Удалить свою card до retirement process; registry удерживает всех readers. */
void dvm_debug_retire(void)
{
    DebugTarget **link;
    DebugTarget *target = current;
    if (!target)
    {
        return;
    }
    fvm_port_sync_lock(dvm_debug_service.lock);
    for (link = &dvm_debug_service.targets; *link && *link != target; link = &(*link)->next)
    {
    }
    if (*link)
    {
        *link = target->next;
    }
    fvm_port_sync_unlock(dvm_debug_service.lock);
    dvm_debug_notice_key(target->local_key);
    current = NULL;
    dvm_migration_trace_clear(&target->migration);
    dvm_migration_grants_clear(&target->migration_grants);
    free(target->migration_state);
    free(target->migration_members);
    fvm_port_sync_destroy(target->wake);
    free(target);
    __atomic_fetch_add(&dvm_debug_service.freed, 1, __ATOMIC_RELAXED);
}


/* EN: Copy borrowed source REG/op/location before execution; no live managed reads by peers.
 * RU: Копировать свои REG/op/location до execution; peers не читают live managed memory. */
void dvm_debug_instruction(const REG *registers, const Inst *instruction, const DVM_DiagnosticLocation *location)
{
    if (!current)
    {
        return;
    }
    fvm_port_sync_lock(current->wake);
    Inst prior;
    const Inst *store = previous_return_store(current, registers, instruction, location, &prior);
    dvm_jit_fault_clear();
    memset(&current->native_fault, 0, sizeof(current->native_fault));
    current->registers = *registers;
    current->migration_pc = registers->PC;
    current->instruction = *instruction;
    current->location = *location;
    current->boundary = 1;
    current->fault = 0;
    current->guard_error = 0;
    current->error[0] = 0;
    if (local_entry_at(current, registers, location) || step_at(current, registers, location))
    {
        dvm_debug_clear_step(current);
        current->requested = 1;
    }
    apply_points(current, registers, location, instruction->op == IRET, store);
    fvm_port_sync_unlock(current->wake);
}


/* EN/RU: Source leaves its pre-instruction boundary; saturate debug-only step count.
 * Source покидает pre-instruction boundary; насыщать debug-only step count. */
void dvm_debug_instruction_enter(void)
{
    if (current)
    {
        fvm_port_sync_lock(current->wake);
        current->boundary = 0;
        current->migration_wait_order = 0;
        free(current->migration_state);
        current->migration_state = NULL;
        current->migration_length = 0;
        free(current->migration_members);
        current->migration_members = NULL;
        current->migration_member_count = 0;
        dvm_migration_grants_clear(&current->migration_grants);
        if (current->steps < ULONG_MAX)
        {
            current->steps++;
        }
        fvm_port_sync_unlock(current->wake);
    }
}


/* EN: Keep the original bounded error before handler. Source alone owns message.
 * RU: Сохранить bounded original error до handler. Message принадлежит source. */
void dvm_debug_fault(const char *message)
{
    if (current)
    {
        fvm_port_sync_lock(current->wake);
        snprintf(current->error, sizeof(current->error), "%s", message);
        dvm_jit_fault_copy(&current->native_fault);
        current->fault = 1;
        current->entry_pending = 0;
        current->guard_error = 0;
        dvm_debug_clear_step(current);
        current->requested = 1;
        current->boundary = 0;
        fvm_port_sync_unlock(current->wake);
        __atomic_fetch_add(&dvm_debug_service.faults, 1, __ATOMIC_RELAXED);
    }
}


/* EN/RU: Record refusal honestly; no frozen memory claim follows this publication.
 * Отметить отказ честно; publication не обещает frozen memory. */
void dvm_debug_stop_refused(void)
{
    if (current)
    {
        fvm_port_sync_lock(current->wake);
        current->refused = 1;
        current->requested = 0;
        current->migration_requested = 0;
        dvm_debug_notice_key(current->local_key);
        fvm_port_sync_unlock(current->wake);
    }
}


/* EN/RU: Read this owner's synchronized pause flag; zero outside debug mode.
 * Прочитать pause flag своего owner под lock; ноль вне debug mode. */
int dvm_debug_requested(void)
{
    int result = 0;
    if (current)
    {
        fvm_port_sync_lock(current->wake);
        result = current->requested;
        fvm_port_sync_unlock(current->wake);
    }
    return result;
}


/* EN/RU: See migration_source.h. No data from Prog.R is used to resume the owner.
 * См. migration_source.h. Prog.R не используется для возобновления владельца. */
Inst *dvm_debug_migration_wait_pc(const REG *registers, unsigned opcode)
{
    Inst *pc = NULL;
    if (current)
    {
        fvm_port_sync_lock(current->wake);
        Inst *admitted = current->migration_pc;
        if (dvm_migration_source_enabled && current->requested && current->migration_requested &&
            !current->fault && !current->terminate && !current->closing &&
            admitted && current->instruction.op == opcode && registers->PC == admitted + 1)
        {
            pc = admitted;
        }
        fvm_port_sync_unlock(current->wake);
    }
    return pc;
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_debug_migration_wait_order(uint64_t order)
{
    if (current)
    {
        fvm_port_sync_lock(current->wake);
        current->migration_wait_order = order;
        fvm_port_sync_unlock(current->wake);
    }
}

/* EN/RU: See debugger.h. / См. debugger.h. */
int dvm_debug_interpreter_only(void)
{
    return current && __atomic_load_n(&current->interpreter_only, __ATOMIC_ACQUIRE);
}

/* EN/RU: See debugger.h. / См. debugger.h. */
void dvm_debug_completed_engine(int engine)
{
    if (current)
    {
        fvm_port_sync_lock(current->wake);
        current->last_engine = engine;
        fvm_port_sync_unlock(current->wake);
    }
}

/* EN/RU: Read this owner's synchronized termination flag; no foreign Prog access.
 * Прочитать termination flag своего owner под lock; без foreign Prog access. */
int dvm_debug_terminated(void)
{
    int result = 0;
    if (current)
    {
        fvm_port_sync_lock(current->wake);
        result = current->terminate;
        fvm_port_sync_unlock(current->wake);
    }
    return result;
}


/* [GC:] EN: Publish borrowed process/REG only after source NATIVE release. Its
 * original continuation/roots remain alive; inspector access holds wake.
 * RU: Публиковать process/REG только после source NATIVE release. Original
 * continuation/roots живы; inspector access удерживает wake. */
void dvm_debug_native_publish(Prog *process, const REG *registers)
{
    if (current)
    {
        fvm_port_sync_lock(current->wake);
        current->process = process;
        current->registers = *registers;
        current->native_ready = 1;
        if (current->requested)
        {
            int state = current->fault ? DebugFaulted : DebugPaused;
            if (current->state != state)
            {
                current->state = state;
                dvm_debug_notice_key(current->local_key);
            }
        }
        fvm_port_sync_unlock(current->wake);
    }
}


/* [GC:] EN: Wait before NATIVE reentry, preserving the source C/TLS continuation.
 * Clear borrowed publication before ACTIVE; never reload REG from a snapshot.
 * RU: Ждать до NATIVE reentry, сохраняя C/TLS continuation source. Снять borrowed
 * publication до ACTIVE; не загружать REG из snapshot. */
static int native_gate(Prog *process, int idle, int reconsider)
{
    int retry = 0;
    if (current)
    {
        fvm_port_sync_lock(current->wake);
        while (current->process == process && current->requested && !current->closing && !current->terminate)
        {
            if (current->migration_requested && !current->fault &&
                (current->boundary ? !dvm_debug_migration_stack_ready(current) : (!idle || reconsider)))
            {
                retry = idle;
                break;
            }
            fvm_port_sync_wait(current->wake);
        }
        current->native_ready = 0;
        current->process = NULL;
        if (current->state != DebugRunning)
        {
            current->state = DebugRunning;
            dvm_debug_notice_key(current->local_key);
        }
        fvm_port_sync_unlock(current->wake);
    }
    return retry;
}


#include "migration_wait.inc"


/* EN/RU: See debugger.h. / См. debugger.h. */
void dvm_debug_native_gate(Prog *process)
{
    native_gate(process, 0, 0);
}


/* EN/RU: See debugger.h. / См. debugger.h. */
int dvm_debug_idle_gate(Prog *process, int reconsider)
{
    return native_gate(process, 1, reconsider);
}


/* EN/RU: Count a continued unhandled error without failing unrelated guests.
 * Учесть continued unhandled error без остановки остальных guests. */
void dvm_debug_unhandled(void)
{
    __atomic_fetch_add(&dvm_debug_service.unhandled, 1, __ATOMIC_RELAXED);
}


/* EN/RU: Return nonzero when continued uncaught errors must affect final app status.
 * Вернуть ненулевой status при continued uncaught errors приложения. */
int dvm_debug_exit_status(void)
{
    return dvm_debug_enabled && __atomic_load_n(&dvm_debug_service.unhandled, __ATOMIC_RELAXED) != 0;
}

/* EN/RU: Trace the active source owner only. / Отслеживать только активного владельца-источника. */
void dvm_debug_migration_begin(unsigned op, const REG *registers)
{
    if (current)
    {
        dvm_migration_trace_begin(&current->migration, op, registers);
    }
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_debug_migration_copy(const void *source, void *target, size_t size)
{
    if (current)
    {
        dvm_migration_trace_copy(&current->migration, source, target, size);
    }
}


/* EN/RU: Commit the decoded store or record an opaque translated step. / Зафиксировать запись или непрозрачный машинный шаг. */
void dvm_debug_migration_end(int translated)
{
    if (current)
    {
        if (translated)
        {
            current->migration.failure = "source has executed translated code";
        }
        else
        {
            dvm_migration_trace_end(&current->migration);
        }
    }
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_debug_migration_alt(const Alt *table, size_t count)
{
    if (current)
    {
        dvm_migration_trace_alt(&current->migration, table, count);
    }
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_debug_migration_import(const Module *owner, const Modlink *link, int ordinal)
{
    if (current)
    {
        dvm_migration_trace_bind(&current->migration, owner, link, ordinal);
    }
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_debug_migration_pop(Frame *frame, Type *type)
{
    if (current)
    {
        dvm_migration_trace_pop(&current->migration, frame, (size_t)type->size);
    }
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_debug_migration_return_span(const void *frame, void *result, size_t size)
{
    if (current)
    {
        current->migration_return_frame = frame;
        current->migration_return_slot = result;
        current->migration_return_size = size;
    }
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_debug_migration_native_return(Frame *frame, Type *type)
{
    if (current)
    {
        void *result;
        memcpy(&result, (uchar *)frame + REGRET * sizeof(WORD), sizeof(result));
        if (current->migration_return_frame == frame && current->migration_return_slot == result)
        {
            dvm_migration_trace_pop(&current->migration, result, current->migration_return_size);
        }
        else if (dvm_migration_slot(&current->migration, result))
        {
            current->migration.failure = "native return overwrote an address cell";
        }
        current->migration_return_frame = NULL;
        current->migration_return_slot = NULL;
        current->migration_return_size = 0;
        dvm_debug_migration_pop(frame, type);
    }
}

/* Copyright (c) 2026 bhgv
 * EN: Freeze and retire a whole captured source job using the existing per-owner debugger gates.
 * RU: Удержать и завершить всю снятую задачу штатными шлюзами владельцев.
 */
#include "lib9.h"
#include "dat.h"
#include "interp.h"
#include "internal.h"
#include "migration_source.h"
#include "managed_workers.h"
#include "runqueue.h"
#include "vfs/cancel.h"
#include <stdlib.h>

extern int dvm_runtime_request_guest_cancel(int pid); /* Existing native guest cancellation route. */

/* EN/RU: Keep copied identity and optional cancel pin. / Копия идентичности и необязательная ссылка отмены. */
typedef struct FreezeWait
{
    int pid; /* Exact resident to wake. */
    DVM_Cancel *cancel; /* Owned cancellation pin until the requested wake is delivered. */
} FreezeWait;


/* EN: Borrow one identity while the registry locks out owner withdrawal.
 * RU: Заимствовать идентичность под замком, который исключает уход владельца. */
static DebugTarget *find(int pid)
{
    DebugTarget *target = dvm_debug_service.targets;
    while (target && target->pid != pid)
    {
        target = target->next;
    }
    return target;
}


/* EN: Verify that the exact original pre-dispatch continuation is still parked.
 * RU: Проверить, что удерживается именно исходное продолжение перед инструкцией. */
static int retained(const DebugTarget *target, unsigned long sequence)
{
    return target && target->requested && target->native_ready && target->boundary &&
        !target->terminate && !target->fault && target->steps == sequence &&
        __atomic_load_n(&target->interpreter_only, __ATOMIC_ACQUIRE);
}


/* EN: Request a pause on each existing source owner. Select interpreter only at acknowledged boundaries.
 * RU: Запросить паузу у каждого владельца. Выбрать интерпретатор только на подтверждённых границах. */
int dvm_debug_migration_freeze(int root, int *ready)
{
    *ready = 0;
    fvm_port_sync_lock(dvm_debug_service.lock);
    const DebugTarget *leader = find(root);
    if (!leader || leader->pid != leader->migration_job)
    {
        fvm_port_sync_unlock(dvm_debug_service.lock);
        return 0;
    }
    size_t count = 0;
    for (DebugTarget *target = dvm_debug_service.targets; target; target = target->next)
    {
        if (target->migration_job == root)
        {
            count++;
        }
    }
    FreezeWait *waits = calloc(count, sizeof(*waits));
    if (!waits)
    {
        fvm_port_sync_unlock(dvm_debug_service.lock);
        return 0;
    }
    *ready = 1;
    size_t i = 0;
    for (DebugTarget *target = dvm_debug_service.targets; target; target = target->next)
    {
        if (target->migration_job != root)
        {
            continue;
        }
        FreezeWait *wait = &waits[i++];
        wait->pid = target->pid;
        fvm_port_sync_lock(target->wake);
        target->requested = 1;
        target->migration_requested = 1;
        if (target->native_ready)
        {
            target->state = target->fault ? DebugFaulted : DebugPaused;
        }
        if (target->native_ready && !target->fault && !target->terminate && dvm_debug_migration_stack_ready(target))
        {
            __atomic_store_n(&target->interpreter_only, 1, __ATOMIC_RELEASE);
        }
        else
        {
            *ready = 0;
            if (target->migration_interrupt && !dvm_cancel_requested(target->migration_interrupt) &&
                dvm_cancel_retain(target->migration_interrupt))
            {
                target->migration_interrupted = 1;
                wait->cancel = target->migration_interrupt;
            }
        }
        fvm_port_sync_signal_all(target->wake);
        fvm_port_sync_unlock(target->wake);
    }
    fvm_port_sync_unlock(dvm_debug_service.lock);
    for (i = 0; i < count; i++)
    {
        if (waits[i].cancel)
        {
            dvm_cancel_request(waits[i].cancel);
            dvm_cancel_release(waits[i].cancel);
        }
        dvm_managed_workers_debug_wake(waits[i].pid);
    }
    free(waits);
    return 1;
}


/* EN: Change every member's gate atomically with respect to the debugger and owner withdrawal.
 * RU: Изменить шлюз каждого участника атомарно относительно отладчика и ухода владельца. */
static int change_group(int pid, unsigned long sequence, int action)
{
    fvm_port_sync_lock(dvm_debug_service.lock);
    DebugTarget *root = find(pid);
    if (!root)
    {
        fvm_port_sync_unlock(dvm_debug_service.lock);
        return 0;
    }
    fvm_port_sync_lock(root->wake);
    size_t count = root->migration_member_count;
    size_t live = 0;
    for (const DebugTarget *entry = dvm_debug_service.targets; entry; entry = entry->next)
    {
        if (entry->migration_job == pid)
        {
            live++;
        }
    }
    DebugTarget **locked = live == count && count && root->migration_state && retained(root, sequence) ?
        calloc(count, sizeof(*locked)) : NULL;
    int *pids = locked ? calloc(count, sizeof(*pids)) : NULL;
    int accepted = pids != NULL;
    size_t held = 0;
    for (size_t i = 0; accepted && i < count; i++)
    {
        const MigrationMember saved = root->migration_members[i];
        DebugTarget *member = find(saved.pid);
        if (!member || (!i && member != root) || (i && member == root))
        {
            accepted = 0;
            break;
        }
        if (member != root)
        {
            fvm_port_sync_lock(member->wake);
        }
        locked[held++] = member;
        pids[i] = member->pid;
        int sealed = action == DVM_MIGRATION_RELEASE || action == DVM_MIGRATION_WITHDRAW;
        accepted = retained(member, saved.sequence) && member->migration_sealed == sealed;
    }
    if (accepted)
    {
        for (size_t i = 0; i < held; i++)
        {
            DebugTarget *member = locked[i];
            member->migration_sealed = action == DVM_MIGRATION_SEAL;
            if (action == DVM_MIGRATION_RETIRE || action == DVM_MIGRATION_WITHDRAW)
            {
                if (action == DVM_MIGRATION_WITHDRAW)
                {
                    DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)member->process;
                    __atomic_store_n(&owner->migration_departed, 1, __ATOMIC_RELEASE);
                }
                member->requested = 0;
                member->migration_requested = 0;
                member->state = DebugRunning;
                member->terminate = 1;
                fvm_port_sync_signal_all(member->wake);
            }
        }
    }
    for (size_t i = 1; i < held; i++)
    {
        fvm_port_sync_unlock(locked[i]->wake);
    }
    fvm_port_sync_unlock(root->wake);
    fvm_port_sync_unlock(dvm_debug_service.lock);
    if (accepted && (action == DVM_MIGRATION_RETIRE || action == DVM_MIGRATION_WITHDRAW))
    {
        for (size_t i = 0; i < held; i++)
        {
            dvm_managed_workers_debug_wake(pids[i]);
            dvm_runtime_request_guest_cancel(pids[i]);
        }
    }
    free(pids);
    free(locked);
    return accepted;
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
int dvm_debug_migration_fence(int pid, unsigned long sequence)
{
    return change_group(pid, sequence, DVM_MIGRATION_RETIRE);
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
int dvm_debug_migration_change(int pid, unsigned long sequence, int action)
{
    return change_group(pid, sequence, action);
}

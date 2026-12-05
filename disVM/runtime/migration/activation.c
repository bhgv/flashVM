/* Copyright (c) 2026 bhgv
 * EN: Publish a restored group only after every dedicated owner has started.
 * RU: Опубликовать восстановленную группу после запуска всех выделенных владельцев.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "raise.h"
#include "kernel.h"
#include "managed_workers.h"
#include "runqueue.h"
#include "vfs/launch/runtime.h"
#include "state_restore.h"
#include "activation.h"
#include "ids.h"
#include <stdint.h>
#include <stdlib.h>


/* EN/RU: Native shared gate and completion ledger, independent of the graph lifetime.
 * Нативный общий шлюз и счётчик завершения, независимые от времени жизни графа. */
typedef struct DVM_MigrationGroup
{
    DVM_LaunchCompletion original; /* Exact original launch callback target. */
    size_t refs; /* One constructor reference plus one per admitted owner. */
    int phase; /* Atomic 0 held, 1 committed, -1 abort. */
    int failed; /* Atomic aggregate of every completed owner's status. */
    uint32_t replay_count; /* Number of local waits withdrawn at the source. */
    uint32_t replay_next; /* Atomic rank permitted before ordinary dispatch. */
} DVM_MigrationGroup;

extern Prog *dvm_runtime_create_continuation(Prog *, const REG *, DVM_LaunchHandoff *,
    const DVM_LaunchCompletion *, const DVM_RestoredOwner *);


/* EN/RU: See activation.h. / См. activation.h. */
int dvm_migration_activation_state(const DVM_MigrationGroup *group)
{
    return __atomic_load_n(&group->phase, __ATOMIC_ACQUIRE);
}


/* EN/RU: See activation.h. / См. activation.h. */
int dvm_migration_replay_ready(const DVM_MigrationGroup *group, uint32_t rank)
{
    uint32_t next = __atomic_load_n(&group->replay_next, __ATOMIC_ACQUIRE);
    return next > group->replay_count || next == rank;
}


/* EN/RU: See activation.h. / См. activation.h. */
int dvm_migration_replay_done(Prog *process)
{
    DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)process;
    uint32_t rank = owner->migration_wait_rank;
    if (!rank)
    {
        return 0;
    }
    owner->migration_wait_rank = 0;
    DVM_MigrationGroup *group = owner->migration_group;
    if (dvm_migration_activation_state(group) > 0)
    {
        if (!__atomic_compare_exchange_n(&group->replay_next, &rank, rank + 1U, 0,
            __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        {
            abort();
        }
        dvm_managed_workers_wake();
    }
    return 1;
}


/* EN: Release one owner completion and report exactly one result for a committed batch.
 * RU: Снять одно владение и выдать ровно один результат запущенной группы. */
void dvm_migration_completion_release(DVM_MigrationGroup *group, int failed)
{
    if (!group)
    {
        return;
    }
    if (failed)
    {
        __atomic_store_n(&group->failed, 1, __ATOMIC_RELEASE);
    }
    if (__atomic_fetch_sub(&group->refs, 1, __ATOMIC_ACQ_REL) == 1)
    {
        if (dvm_migration_activation_state(group) > 0 && group->original.report)
        {
            group->original.report(group->original.state, __atomic_load_n(&group->failed, __ATOMIC_ACQUIRE));
        }
        free(group);
    }
}


/* EN/RU: See activation.h. / См. activation.h. */
int dvm_migration_completion_retain(DVM_MigrationGroup *group)
{
    if (!group)
    {
        return 1;
    }
    size_t refs = __atomic_load_n(&group->refs, __ATOMIC_RELAXED);
    while (refs != SIZE_MAX && refs)
    {
        if (__atomic_compare_exchange_n(&group->refs, &refs, refs + 1, 0,
            __ATOMIC_RELAXED, __ATOMIC_RELAXED))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Drop the completed owner's share of the restored job.
 * RU: Снять долю завершившегося владельца восстановленной задачи. */
static void release_owner(void *state, int failed)
{
    dvm_migration_completion_release(state, failed);
}


/* EN: Borrow one unpublished resident and create its gated dedicated owner.
 * RU: Заимствовать неопубликованного резидента и создать владельца за шлюзом. */
typedef struct StartResident
{
    Prog *parent; /* Borrowed, retained by the closed activation gate. */
    RestoreResident *resident; /* Private stack and registers. */
    DVM_LaunchHandoff *handoff; /* The first owner adopts the exact staged context. */
    DVM_RestoredOwner owner; /* Borrowed member-specific descriptor view and guest identity. */
    const DVM_LaunchCompletion *completion; /* Borrowed shared native gate. */
    Prog *process; /* Published shell, still unable to dispatch. */
} StartResident;


/* EN: Transfer one valid resident to its dedicated worker.
 * RU: Передать проверенного резидента его выделенному потоку. */
static int start_one(void *state)
{
    StartResident *start = state;
    start->process = dvm_runtime_create_continuation(start->parent, &start->resident->registers,
        start->handoff, start->completion, &start->owner);
    return start->process != NULL;
}


/* EN/RU: See activation.h. / См. activation.h. */
int dvm_migration_activate(MigrationRestore *state, DVM_LaunchHandoff *handoff,
    const DVM_LaunchCompletion *completion)
{
    DVM_MigrationGroup *group = calloc(1, sizeof(*group));
    Prog **processes = calloc(state->resident_count, sizeof(*processes));
    DVM_MigrationIds *ids = state->last_pid ? dvm_migration_ids_create((int)state->last_pid) : NULL;
    if (!group || !processes || (state->last_pid && !ids))
    {
        free(processes);
        free(group);
        dvm_migration_ids_release(ids);
        return 0;
    }
    group->original = *completion;
    group->refs = 1;
    group->replay_count = state->wait_count;
    group->replay_next = 1;
    const DVM_LaunchCompletion child = {.report = release_owner, .state = group,
        .request_identity = completion->state, .group = group};
    int ok = 1;
#ifdef DVM_TERMINAL_LAUNCH
    if (state->ui)
    {
        ok = dvm_paired_ui_stage(state->ui, state->objects[state->ui_input].value,
            state->objects[state->ui_output].value, handoff);
    }
#endif
    for (uint32_t i = 0; ok && i < state->resident_count; i++)
    {
        RestoreResident *resident = &state->residents[i];
        StartResident start = {.parent = i ? processes[resident->parent] : NULL, .resident = resident,
            .handoff = i ? NULL : handoff, .completion = &child,
            .owner = {.ids = ids, .pid = (int)resident->guest_pid,
                .files = i && state->file_tables ? state->residents[resident->file_owner].files : NULL}};
        __atomic_fetch_add(&group->refs, 1, __ATOMIC_RELAXED);
        if (!kprotect(start_one, &start))
        {
            release_owner(group, 1);
            ok = 0;
            break;
        }
        processes[i] = start.process;
        ((DVM_RuntimeProcess *)start.process)->migration_wait_rank = resident->wait_rank;
        resident->published = 1;
        state->published = 1;
    }
    if (ok && completion->started)
    {
        completion->started(completion->state, processes[0]->pid);
    }
#ifdef DVM_TERMINAL_LAUNCH
    if (state->ui)
    {
        dvm_paired_ui_commit(state->ui, ok ? processes[0]->pid : 0);
        if (ok)
        {
            state->ui = NULL;
        }
    }
#endif
    __atomic_store_n(&group->phase, ok ? 1 : -1, __ATOMIC_RELEASE);
    dvm_managed_workers_wake();
    release_owner(group, !ok);
    dvm_migration_ids_release(ids);
    free(processes);
    return ok;
}

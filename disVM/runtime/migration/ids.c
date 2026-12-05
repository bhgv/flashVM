/* Copyright (c) 2026 bhgv
 * EN: Hosted resident IDs remain private to the scheduler when a job moves.
 * RU: Идентичности резидентов хоста остаются внутренними для планировщика при переносе.
 */
#include "lib9.h"
#include "dat.h"
#include "interp.h"
#include "runqueue.h"
#include "ids.h"
#include <limits.h>
#include <stdlib.h>

struct DVM_MigrationIds
{
    unsigned refs; /* Atomic native owners of the common counter. */
    int last; /* Atomic last allocated portable PID. */
};


/* EN/RU: See ids.h. / См. ids.h. */
DVM_MigrationIds *dvm_migration_ids_create(int last)
{
    DVM_MigrationIds *ids = last > 0 ? malloc(sizeof(*ids)) : NULL;
    if (ids)
    {
        *ids = (DVM_MigrationIds){.refs = 1, .last = last};
    }
    return ids;
}


/* EN/RU: See ids.h. / См. ids.h. */
int dvm_migration_ids_retain(DVM_MigrationIds *ids)
{
    if (!ids)
    {
        return 1;
    }
    unsigned refs = __atomic_load_n(&ids->refs, __ATOMIC_RELAXED);
    while (refs && refs < UINT_MAX)
    {
        if (__atomic_compare_exchange_n(&ids->refs, &refs, refs + 1U, 0,
            __ATOMIC_RELAXED, __ATOMIC_RELAXED))
        {
            return 1;
        }
    }
    return 0;
}


/* EN/RU: See ids.h. / См. ids.h. */
void dvm_migration_ids_release(DVM_MigrationIds *ids)
{
    if (ids && __atomic_sub_fetch(&ids->refs, 1U, __ATOMIC_ACQ_REL) == 0)
    {
        free(ids);
    }
}


/* EN/RU: See ids.h. / См. ids.h. */
int dvm_migration_ids_next(DVM_MigrationIds *ids)
{
    int last = __atomic_load_n(&ids->last, __ATOMIC_RELAXED);
    while (last < INT_MAX)
    {
        if (__atomic_compare_exchange_n(&ids->last, &last, last + 1, 0,
            __ATOMIC_RELAXED, __ATOMIC_RELAXED))
        {
            return last + 1;
        }
    }
    return 0;
}


/* EN/RU: See ids.h. / См. ids.h. */
int dvm_migration_ids_last(DVM_MigrationIds *ids)
{
    return ids ? __atomic_load_n(&ids->last, __ATOMIC_RELAXED) : dvm_runtime_last_pid();
}


/* EN/RU: See ids.h. / См. ids.h. */
int dvm_process_guest_pid(const Prog *process)
{
    int guest = ((const DVM_RuntimeProcess *)process)->migration_pid;
    return guest ? guest : process->pid;
}

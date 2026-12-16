/* Copyright (c) 2026 bhgv
 * [GC:] EN: Store synchronized, heap-independent snapshots for local references.
 * RU: Хранить синхронизированные снимки локальных ссылок вне куч VM.
 */
#include "local_cells.hpp"
#include "local_class_cell.hpp"
#include "variable_refs.hpp"
#include "../../ports/channel_sync.h"
#include "../core/runtime.hpp"
#include "flashvm/serialization.h"
#include <climits>
#include <cstdlib>
#include <cstring>
#include <new>

struct ClassCellReader;

struct FVM_LocalCell
{
    FVM_PortSync *lock;    /* Protects the reference count and current snapshot. */
    unsigned long leases;  /* Native owners, independent of collections in either context. */
    unsigned char *bytes;  /* Complete encoded snapshot, owned by this cell. */
    size_t size;          /* Length of bytes. */
    FVM_RefConvert convert; /* Optional immutable slot coercion, valid in every local heap. */
    FVM_ClassCellType type; /* Immutable declaration identity for an authored slot. */
    FVM_ClassCellSnapshot *snapshot; /* Current class-typed snapshot when type.plan is set. */
    ClassCellReader *readers; /* Active receiving heaps' plan sets, under lock. */
};


/* EN: Own one local holder's lease and record the plans that holder keeps rooted.
 * RU: Владеть арендой локального держателя и хранить набор удерживаемых им планов. */
struct ClassCellReader
{
    FVM_LocalCell *cell;           /* Shared native state retained by this reader. */
    ClassCellReader *next;        /* Next active manifest, protected by cell's lock. */
    FVM_ClassCellPlanSet plans;  /* Exact plan identities with a root in the receiving holder. */
};


/* EN: Check whether every plan in snapshot can be restored by reader.
 * RU: Проверить, доступны ли принимающему reader все планы снимка. */
static bool can_read(const ClassCellReader &reader, const FVM_ClassCellSnapshot &snapshot)
{
    for (size_t i = 0; i < snapshot.plans.size(); ++i)
    {
        if (reader.plans.find(snapshot.plans[i]) == reader.plans.end())
        {
            return false;
        }
    }
    return true;
}


/* EN: Retire a holder's admission and release its separate cell lease on any thread.
 * RU: Снять допуск держателя и освободить его аренду ячейки из любого потока. */
static void release_reader(void *state)
{
    ClassCellReader *reader = static_cast<ClassCellReader *>(state);
    FVM_LocalCell *cell = reader->cell;
    fvm_port_sync_lock(cell->lock);
    ClassCellReader **position = &cell->readers;
    while (*position != reader)
    {
        position = &(*position)->next;
    }
    *position = reader->next;
    fvm_port_sync_unlock(cell->lock);
    delete reader;
    fvm_local_cell_release(cell);
}


/* EN: Drop one snapshot lease outside execution of AVM2 code. Cell remains retained by the caller.
 * RU: Снять аренду снимка вне исполнения AVM2. Ячейку удерживает вызывающий код. */
static void release_snapshot(FVM_LocalCell *cell, FVM_ClassCellSnapshot *snapshot)
{
    if (snapshot)
    {
        fvm_port_sync_lock(cell->lock);
        const bool last = --snapshot->leases == 0;
        fvm_port_sync_unlock(cell->lock);
        if (last)
        {
            delete snapshot;
        }
    }
}


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_cell_create(FVM_Context *context, const FVM_Value *initial, FVM_RefConvert convert,
                                 const FVM_RefConstraint *constraint, FVM_LocalCell **out)
{
    FVM_ClassCellType type = {};
    const FVM_Result typed = fvm_class_cell_type(constraint, type);
    if (typed != FVM_OK)
    {
        return typed;
    }
    FVM_LocalCell *cell = new (std::nothrow) FVM_LocalCell;
    if (!cell)
    {
        return FVM_OUT_OF_MEMORY;
    }
    cell->lock = fvm_port_sync_create();
    cell->leases = 1;
    cell->bytes = NULL;
    cell->size = 0;
    cell->convert = convert;
    cell->type = type;
    cell->snapshot = NULL;
    cell->readers = NULL;
    const FVM_Result status = cell->lock ? fvm_local_cell_write(context, cell, initial) : FVM_OUT_OF_MEMORY;
    if (status != FVM_OK)
    {
        fvm_local_cell_release(cell);
        return status;
    }
    *out = cell;
    return FVM_OK;
}


/* [GC:] EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_cell_constraint(FVM_Context *context, const FVM_LocalCell *cell, FVM_RefConstraint &out)
{
    return fvm_class_cell_constraint(context, cell->type, out);
}


/* [GC:] EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_cell_bind(FVM_Context *context, FVM_LocalCell *cell, FVM_Object &holder)
{
    if (!cell->type.plan)
    {
        holder.resource = cell;
        holder.release_resource = fvm_local_cell_release;
        return FVM_OK;
    }
    ClassCellReader *reader = new (std::nothrow) ClassCellReader;
    if (!reader)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result;
    try
    {
        result = fvm_class_cell_enroll(context, holder, reader->plans);
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result != FVM_OK)
    {
        delete reader;
        return result;
    }
    fvm_port_sync_lock(cell->lock);
    const bool ready = can_read(*reader, *cell->snapshot);
    if (ready)
    {
        reader->cell = cell;
        reader->next = cell->readers;
        cell->readers = reader;
    }
    fvm_port_sync_unlock(cell->lock);
    if (!ready)
    {
        delete reader;
        return fvm_class_cell_missing_plan(context);
    }
    holder.resource = reader;
    holder.release_resource = release_reader;
    return FVM_OK;
}


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_cell_retain(FVM_LocalCell *cell)
{
    fvm_port_sync_lock(cell->lock);
    const bool available = cell->leases < ULONG_MAX;
    if (available)
    {
        ++cell->leases;
    }
    fvm_port_sync_unlock(cell->lock);
    return available ? FVM_OK : FVM_OUT_OF_MEMORY;
}


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
void fvm_local_cell_release(void *state)
{
    FVM_LocalCell *cell = static_cast<FVM_LocalCell *>(state);
    if (!cell)
    {
        return;
    }
    if (cell->lock)
    {
        fvm_port_sync_lock(cell->lock);
        const bool last = --cell->leases == 0;
        fvm_port_sync_unlock(cell->lock);
        if (!last)
        {
            return;
        }
        fvm_port_sync_destroy(cell->lock);
    }
    fvm_serialized_free(cell->bytes);
    delete cell->snapshot;
    delete cell;
}


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_cell_read(FVM_Context *context, FVM_LocalCell *cell, const FVM_Object *holder, FVM_Value *out)
{
    fvm_port_sync_lock(cell->lock);
    if (cell->type.plan)
    {
        FVM_ClassCellSnapshot *snapshot = cell->snapshot;
        const bool retained = snapshot && snapshot->leases < ULONG_MAX;
        if (retained)
        {
            ++snapshot->leases;
        }
        fvm_port_sync_unlock(cell->lock);
        if (!retained)
        {
            return FVM_OUT_OF_MEMORY;
        }
        const FVM_Result result = holder ? fvm_class_cell_decode(context, *snapshot, *holder, out) : FVM_INVALID_ARGUMENT;
        release_snapshot(cell, snapshot);
        return result;
    }
    const size_t size = cell->size;
    void *copy = std::malloc(size);
    if (copy)
    {
        std::memcpy(copy, cell->bytes, size);
    }
    fvm_port_sync_unlock(cell->lock);
    if (!copy)
    {
        return FVM_OUT_OF_MEMORY;
    }
    /* [GC:] Build the receiver's graph after unlocking the native data. */
    const FVM_Result status = fvm_value_deserialize(context, copy, size, out);
    std::free(copy);
    return status;
}


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_cell_write(FVM_Context *context, FVM_LocalCell *cell, const FVM_Value *value)
{
    if (fvm_validate_value(context, value) != FVM_OK || fvm_is_variable_ref(value))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (cell->type.plan)
    {
        FVM_ClassCellSnapshot *copy = NULL;
        const FVM_Result result = fvm_class_cell_encode(context, cell->type, *value, copy);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_port_sync_lock(cell->lock);
        for (const ClassCellReader *reader = cell->readers; reader; reader = reader->next)
        {
            if (!can_read(*reader, *copy))
            {
                fvm_port_sync_unlock(cell->lock);
                delete copy;
                return fvm_class_cell_missing_plan(context);
            }
        }
        FVM_ClassCellSnapshot *retired = cell->snapshot;
        cell->snapshot = copy;
        fvm_port_sync_unlock(cell->lock);
        release_snapshot(cell, retired);
        return FVM_OK;
    }
    FVM_Value converted = *value;
    FVM_Result status = cell->convert ? cell->convert(context, converted) : FVM_OK;
    if (status != FVM_OK)
    {
        return status;
    }
    unsigned char *bytes;
    size_t size;
    status = fvm_local_snapshot(context, &converted, &bytes, &size, true);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_port_sync_lock(cell->lock);
    unsigned char *retired = cell->bytes;
    cell->bytes = bytes;
    cell->size = size;
    fvm_port_sync_unlock(cell->lock);
    fvm_serialized_free(retired);
    return FVM_OK;
}

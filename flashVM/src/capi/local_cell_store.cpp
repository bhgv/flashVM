/* Copyright (c) 2026 bhgv
 * [GC:] EN: Store synchronized, heap-independent snapshots for local references.
 * RU: Хранить синхронизированные снимки локальных ссылок вне куч VM.
 */
#include "local_cells.hpp"
#include "variable_refs.hpp"
#include "../../ports/channel_sync.h"
#include "../core/runtime.hpp"
#include "flashvm/serialization.h"
#include <climits>
#include <cstdlib>
#include <cstring>
#include <new>


struct FVM_LocalCell
{
    FVM_PortSync *lock;    /* Protects the reference count and current snapshot. */
    unsigned long leases;  /* Native owners, independent of collections in either context. */
    unsigned char *bytes;  /* Complete encoded snapshot, owned by this cell. */
    size_t size;          /* Length of bytes. */
    FVM_RefConvert convert; /* Optional immutable slot coercion, valid in every local heap. */
};


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_cell_create(FVM_Context *context, const FVM_Value *initial, FVM_RefConvert convert, FVM_LocalCell **out)
{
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
    const FVM_Result status = cell->lock ? fvm_local_cell_write(context, cell, initial) : FVM_OUT_OF_MEMORY;
    if (status != FVM_OK)
    {
        fvm_local_cell_release(cell);
        return status;
    }
    *out = cell;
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
    delete cell;
}


/* EN/RU: See local_cells.hpp. / См. local_cells.hpp. */
FVM_Result fvm_local_cell_read(FVM_Context *context, FVM_LocalCell *cell, FVM_Value *out)
{
    fvm_port_sync_lock(cell->lock);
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

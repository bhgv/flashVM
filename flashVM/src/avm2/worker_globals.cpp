/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep worker package metadata and read values from the shared input graph.
 * RU: Хранить метаданные пакетов потока и брать значения из общего входного графа.
 */
#include "worker_globals.hpp"
#include "activation.hpp"
#include "instance.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/execution.h"
#include "flashvm/table.h"

namespace fvm_avm2
{
namespace
{
enum SlotFlag
{
    Initialized = 1, /* Source had written the fixed slot. */
    Unshared = 2,    /* Owner-only reference. Reading it in the worker is an error. */
    ClassAlias = 4   /* Numeric packet entry naming a worker-local class. */
};


}
using fvm_movieclip_storage::number;


/* [GC:] EN/RU: See worker_globals.hpp. / См. worker_globals.hpp. */
FVM_Result WorkerGlobals::capture(const FVM_AVM2Movie &movie, fvm_detail::vector<FVM_Value> &values,
                                  WorkerSlots &slots, FVM_ExecutionWorkScope &work)
{
    for (size_t i = 0; i < movie.visible; ++i)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        const Entry &entry = movie.entries[i];
        if (!entry.state.ready && !entry.state.initializing)
        {
            continue;
        }
        if (entry.slot_count > FVM_EXEC_MAX_LITERAL_ENTRIES - values.size())
        {
            return FVM_OUT_OF_MEMORY;
        }
        entries_.push_back(i);
        for (size_t slot = 0; slot < entry.slot_count; ++slot)
        {
            unsigned char flags = movie.slots[entry.slots + slot].initialized ? Initialized : 0;
            FVM_Value value = entry.state.values[slot + 1];
            const size_t alias = class_index(movie, value);
            if (alias != FVM_AVM2_NO_CLASS)
            {
                flags |= ClassAlias;
                value = number(alias);
            }
            else
            {
                bool portable = false;
                if (entry.state.isolated.empty() || !entry.state.isolated[slot])
                {
                    const FVM_Result result = slots.accepts(value, portable);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                }
                if (!portable)
                {
                    flags |= Unshared;
                    fvm_value_undefined(&value);
                }
            }
            flags_.push_back(flags);
            values.push_back(value);
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_globals.hpp. / См. worker_globals.hpp. */
FVM_Result WorkerGlobals::restore(FVM_AVM2Movie &movie, FVM_Object *root, FVM_Object *packet, size_t cursor,
                                  size_t limit, FVM_ExecutionWorkScope &work) const
{
    size_t flag = 0;
    for (size_t i = 0; i < entries_.size(); ++i)
    {
        const size_t index = entries_[i];
        Script script(movie.owner, movie, index, root, work);
        const FVM_Result ready = script.prepare_global(limit);
        if (ready != FVM_OK)
        {
            return ready;
        }
        Entry &entry = movie.entries[index];
        if (entry.slot_count > limit - movie.state_bytes)
        {
            return FVM_OUT_OF_MEMORY;
        }
        movie.state_bytes += entry.slot_count;
        entry.state.isolated.resize(entry.slot_count);
        for (size_t slot = 0; slot < entry.slot_count; ++slot)
        {
            const unsigned char flags = flags_[flag++];
            FVM_Result result = fvm_table_get_index(movie.owner, packet, cursor++, &entry.state.values[slot + 1]);
            if (result != FVM_OK)
            {
                return result;
            }
            if (flags & ClassAlias)
            {
                FVM_Value &value = entry.state.values[slot + 1];
                value = movie.classes[static_cast<size_t>(value.number)].scope.back();
            }
            entry.state.isolated[slot] = (flags & Unshared) != 0;
            movie.slots[entry.slots + slot].initialized = (flags & Initialized) != 0;
        }
        entry.state.ready = true;
    }
    return FVM_OK;
}
}

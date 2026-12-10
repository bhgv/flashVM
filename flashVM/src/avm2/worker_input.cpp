/* Copyright (c) 2026 bhgv
 * [GC:] EN: Preserve graph identity and route explicit references through existing cells.
 * RU: Сохранять связи графа и передавать явные ссылки через существующие ячейки.
 */
#include "worker_input.hpp"
#include "../capi/variable_refs.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/transfer_resource.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/execution.h"
#include "flashvm/table.h"

namespace fvm_avm2
{


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
WorkerInput::WorkerInput() : graph_(0)
{
}


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
WorkerInput::~WorkerInput()
{
    for (size_t i = 0; i < refs_.size(); ++i)
    {
        fvm_worker_value_free(refs_[i].record);
    }
    fvm_worker_value_free(graph_);
}


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
FVM_Result WorkerInput::write(FVM_Context *owner, const fvm_detail::vector<FVM_Value> &values)
{
    if (values.size() > FVM_EXEC_MAX_LITERAL_ENTRIES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    typedef fvm_detail::map<size_t, unsigned long> FirstSlot;
    FirstSlot references;
    fvm_detail::vector<FVM_Value> copy(values);
    FVM_ValueVectorRootScope roots(owner, copy);
    for (unsigned long i = 0; i < values.size(); ++i)
    {
        if (!fvm_is_variable_ref(&values[i]))
        {
            continue;
        }
        if (!owner->async_setup.record_codec)
        {
            return FVM_UNSUPPORTED;
        }
        const size_t ref = reinterpret_cast<size_t>(values[i].object);
        const FirstSlot::const_iterator prior = references.find(ref);
        const Reference slot = {i, prior == references.end() ? i : prior->second, 0};
        if (slot.source == i)
        {
            references[ref] = i;
        }
        refs_.push_back(slot);
        fvm_value_undefined(&copy[i]);
    }

    FVM_Value packet;
    FVM_Result result = fvm_exec_literal_array(owner, static_cast<unsigned int>(copy.size()), copy.begin(), &packet);
    if (result == FVM_OK)
    {
        result = fvm_worker_value_write(owner, &packet, &graph_);
    }
    for (size_t i = 0; result == FVM_OK && i < refs_.size(); ++i)
    {
        Reference &slot = refs_[i];
        if (slot.source == slot.target)
        {
            result = fvm_worker_value_write(owner, &values[slot.target], &slot.record);
        }
    }
    return result;
}


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
FVM_Result WorkerInput::read(FVM_Context *worker, FVM_Value &out) const
{
    FVM_Value packet;
    FVM_Result result = fvm_worker_value_read(worker, graph_, &packet);
    if (result != FVM_OK)
    {
        return result;
    }
    if (packet.type != FVM_VALUE_OBJECT || !packet.object || packet.object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope root(worker, packet.object);
    for (size_t i = 0; i < refs_.size(); ++i)
    {
        const Reference &slot = refs_[i];
        FVM_Value ref;
        result = slot.record ? fvm_worker_value_read(worker, slot.record, &ref) :
            fvm_table_get_index(worker, packet.object, slot.source, &ref);
        if (result != FVM_OK || !fvm_is_variable_ref(&ref))
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
        FVM_ObjectRootScope keep(worker, ref.object);
        result = fvm_array_store_own(worker, packet.object, slot.target, ref);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    out = packet;
    return FVM_OK;
}
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Preserve graph identity and route explicit references through existing cells.
 * RU: Сохранять связи графа и передавать явные ссылки через существующие ячейки.
 */
#include "worker_input.hpp"
#include "data_literals.hpp"
#include "initializer.hpp"
#include "../capi/local_cells.hpp"
#include "../capi/variable_refs.hpp"
#include "../core/transfer_resource.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/execution.h"
#include "flashvm/serialization.h"

namespace fvm_avm2
{


/* [GC:] EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
FVM_Result discover_worker_plans(const FVM_AVM2Movie &movie, const fvm_detail::vector<FVM_Value> &values,
                                 FVM_ExecutionWorkScope &work, WorkerDiscoveredPlans &plans)
{
    FVM_Value packet;
    const FVM_Result result = packed_array(movie.owner, work, values.size(), values.begin(), packet);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_ObjectRootScope root(movie.owner, packet.object);
    const WorkerGraphCapture graph = {movie, 0, 0, 0, 0, &plans};
    return fvm_local_worker_probe(movie.owner, packet, work, graph);
}


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
FVM_Result WorkerSlots::accepts(const FVM_Value &value, bool &portable)
{
    portable = fvm_is_variable_ref(&value) || (value.type != FVM_VALUE_OBJECT && !value.metatable);
    if (portable || value.type != FVM_VALUE_OBJECT || !value.object || value.metatable)
    {
        return FVM_OK;
    }
    const size_t identity = reinterpret_cast<size_t>(value.object);
    const fvm_detail::map<size_t, bool>::const_iterator match = seen_.find(identity);
    if (match != seen_.end())
    {
        portable = match->second;
        return FVM_OK;
    }
    const WorkerGraphCapture arrays = {movie_, 0, 0, 0, plans_, 0};
    const FVM_Result result = fvm_worker_value_probe(movie_.owner, value, work_, &arrays);
    if (result != FVM_OK && result != FVM_UNSUPPORTED)
    {
        return result;
    }
    portable = result == FVM_OK;
    seen_[identity] = portable;
    return FVM_OK;
}


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
WorkerInput::WorkerInput() : bytes_(0), size_(0), holds_(0)
{
}


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
WorkerInput::~WorkerInput()
{
    fvm_worker_input_free(holds_);
    fvm_serialized_free(bytes_);
}


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
FVM_Result WorkerInput::write(const FVM_AVM2Movie &movie, const fvm_detail::vector<FVM_Value> &values,
                              FVM_ExecutionWorkScope &work, const WorkerPlanLookup &plans, bool use_session)
{
    if (values.size() > FVM_EXEC_MAX_LITERAL_ENTRIES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Value packet;
    const FVM_Result result = packed_array(movie.owner, work, values.size(), values.begin(), packet);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_ObjectRootScope root(movie.owner, packet.object);
    const WorkerGraphCapture arrays = {movie, &arrays_, &classes_, &methods_, &plans, 0};
    return fvm_worker_input_write(movie.owner, &packet, &bytes_, &size_, 0, &holds_, use_session, &arrays);
}


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
FVM_Result WorkerInput::read(FVM_AVM2Movie &worker, FVM_Value &out, const WorkerPlanLookup &plans,
                             bool initialize_lazy) const
{
    FVM_Value packet;
    const WorkerGraphRestore arrays = {worker, arrays_, classes_, methods_, &plans};
    FVM_Result result = arrays.prepare_classes(initialize_lazy);
    if (result == FVM_OK)
    {
        result = fvm_worker_input_read(worker.owner, bytes_, size_, holds_, &packet, &arrays);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (packet.type != FVM_VALUE_OBJECT || !packet.object || packet.object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = packet;
    return FVM_OK;
}
}

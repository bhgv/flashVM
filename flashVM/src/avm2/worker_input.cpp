/* Copyright (c) 2026 bhgv
 * [GC:] EN: Preserve graph identity and route explicit references through existing cells.
 * RU: Сохранять связи графа и передавать явные ссылки через существующие ячейки.
 */
#include "worker_input.hpp"
#include "data_literals.hpp"
#include "../core/transfer_resource.hpp"
#include "../core/runtime.hpp"
#include "flashvm/execution.h"

namespace fvm_avm2
{


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
WorkerInput::WorkerInput() : graph_(0)
{
}


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
WorkerInput::~WorkerInput()
{
    fvm_worker_value_free(graph_);
}


/* EN/RU: See worker_input.hpp. / См. worker_input.hpp. */
FVM_Result WorkerInput::write(FVM_Context *owner, const fvm_detail::vector<FVM_Value> &values,
                              FVM_ExecutionWorkScope &work)
{
    if (values.size() > FVM_EXEC_MAX_LITERAL_ENTRIES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Value packet;
    const FVM_Result result = packed_array(owner, work, values.size(), values.begin(), packet);
    return result == FVM_OK ? fvm_worker_value_write(owner, &packet, &graph_) : result;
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
    out = packet;
    return FVM_OK;
}
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Carry a detached worker result or an explicit shared-cell reference.
 * RU: Переносить отделённый результат потока либо явную ссылку на общую ячейку.
 */
#include "../core/transfer_resource.hpp"
#include "../avm2/worker_array_graph.hpp"
#include "../avm2/worker_return.hpp"
#include "../core/object_root_scope.hpp"
#include "local_cells.hpp"
#include "variable_refs.hpp"
#include "flashvm/serialization.h"
#include <new>


/* EN: Own a graph packet, a local cell lease or a one-use Styx record.
 * RU: Владеть графом, арендой локальной ячейки или одноразовой записью Styx. */
struct FVM_WorkerValue
{
    unsigned char *bytes;   /* Copied graph without heap pointers. */
    size_t size;            /* Length of bytes. */
    void *holds;            /* Local handles, retained while the graph is in transit. */
    FVM_LocalCell *cell;    /* Explicit process-local live reference. */
    FVM_WorkerRecord *ref;  /* Explicit live reference with a session enrollment. */
    fvm_avm2::WorkerReturnedPlans *loaded; /* Owned result packet for newly loaded plans. */
    fvm_detail::vector<fvm_avm2::WorkerInstanceBinding> arrays; /* Origin-domain identities outside the wire graph. */
    fvm_avm2::WorkerClassBindings classes; /* Class identities outside the wire graph. */
    fvm_avm2::WorkerMethodBindings methods; /* Bound method identities outside the wire graph. */


    /* EN: Initialize an empty result with no retained cell or graph.
     * RU: Инициализировать пустой результат без удерживаемой ячейки или графа. */
    FVM_WorkerValue() : bytes(0), size(0), holds(0), cell(0), ref(0), loaded(0)
    {
    }
};


/* [GC:] EN: Capture the AVM2 graph and the state of any newly loaded definitions it carries.
 * RU: Снять граф AVM2 и состояние новых определений, вошедших в него. */
static FVM_Result capture_worker_graph(const FVM_AVM2Movie &source, const FVM_Value &value, FVM_WorkerValue &record,
                                       bool use_session, const fvm_avm2::WorkerPlanLookup *plans,
                                       FVM_ExecutionWorkScope *return_work)
{
    if (plans && return_work)
    {
        try
        {
            record.loaded = new fvm_avm2::WorkerReturnedPlans(plans->size());
            const FVM_Result captured = record.loaded->capture(source, value, *plans, *return_work, use_session);
            if (captured != FVM_NOT_FOUND)
            {
                return captured;
            }
            delete record.loaded;
            record.loaded = 0;
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    const fvm_avm2::WorkerGraphCapture capture = {source, &record.arrays, &record.classes, &record.methods, plans, 0};
    return fvm_worker_input_write(source.owner, &value, &record.bytes, &record.size, 0,
        &record.holds, use_session, &capture);
}


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_value_write(FVM_Context *context, const FVM_Value *value, FVM_WorkerValue **out,
                                bool use_session, const FVM_AVM2Movie *source, const fvm_avm2::WorkerPlanLookup *plans,
                                FVM_ExecutionWorkScope *return_work)
{
    if (!context || !out || fvm_validate_value(context, value) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope root(context, value->type == FVM_VALUE_OBJECT ? value->object : 0);
    const bool ref = fvm_is_variable_ref(value);
    const bool session = ref && use_session && context->async_setup.record_codec && !fvm_variable_ref_constraint(value->object) &&
        !fvm_local_ref_shared(value->object);
    FVM_WorkerValue *record = new (std::nothrow) FVM_WorkerValue();
    if (!record)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result;
    if (session)
    {
        result = fvm_worker_record_write(context, value, &record->ref);
    }
    else if (ref)
    {
        result = fvm_local_ref_export(context, value->object, &record->cell);
    }
    else if (source)
    {
        result = capture_worker_graph(*source, *value, *record, use_session, plans, return_work);
    }
    else
    {
        result = fvm_worker_input_write(context, value, &record->bytes, &record->size, 0, &record->holds, use_session);
    }
    if (result != FVM_OK)
    {
        fvm_worker_value_free(record);
        return result;
    }
    *out = record;
    return FVM_OK;
}


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_value_read(FVM_Context *context, const FVM_WorkerValue *record, FVM_Value *out,
                                 FVM_AVM2Movie *target, const fvm_avm2::WorkerPlanLookup *plans)
{
    if (!context || !record || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (record->cell)
    {
        return fvm_local_ref_import(context, record->cell, out);
    }
    if (record->loaded)
    {
        return target && plans ? record->loaded->restore(*target, *plans, *out) : FVM_UNSUPPORTED;
    }
    if (!record->arrays.empty() || !record->classes.empty() || !record->methods.empty())
    {
        if (!target)
        {
            return FVM_UNSUPPORTED;
        }
        const fvm_avm2::WorkerGraphRestore restore = {*target, record->arrays, record->classes, record->methods, plans};
        const FVM_Result ready = restore.prepare_classes(true);
        return ready == FVM_OK ? fvm_worker_input_read(context, record->bytes, record->size, record->holds, out, &restore) : ready;
    }
    return record->ref ? fvm_worker_record_read(context, record->ref, out) :
        fvm_worker_input_read(context, record->bytes, record->size, record->holds, out);
}


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
void fvm_worker_value_free(FVM_WorkerValue *record)
{
    if (record)
    {
        fvm_worker_record_free(record->ref);
        fvm_local_cell_release(record->cell);
        fvm_worker_input_free(record->holds);
        fvm_serialized_free(record->bytes);
        delete record->loaded;
        delete record;
    }
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Carry a detached worker result or an explicit shared-cell reference.
 * RU: Переносить отделённый результат потока либо явную ссылку на общую ячейку.
 */
#include "../core/transfer_resource.hpp"
#include "../avm2/worker_array_graph.hpp"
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
    fvm_detail::vector<fvm_avm2::WorkerInstanceBinding> arrays; /* Origin-domain identities outside the wire graph. */
    fvm_avm2::WorkerClassBindings classes; /* Class identities outside the wire graph. */
    fvm_avm2::WorkerMethodBindings methods; /* Bound method identities outside the wire graph. */


    /* EN: Initialize an empty result with no retained cell or graph.
     * RU: Инициализировать пустой результат без удерживаемой ячейки или графа. */
    FVM_WorkerValue() : bytes(0), size(0), holds(0), cell(0), ref(0)
    {
    }
};


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_value_write(FVM_Context *context, const FVM_Value *value, FVM_WorkerValue **out,
                                bool use_session, const FVM_AVM2Movie *source, const fvm_avm2::WorkerPlanLookup *plans)
{
    if (!context || !out || fvm_validate_value(context, value) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope root(context, value->type == FVM_VALUE_OBJECT ? value->object : 0);
    const bool ref = fvm_is_variable_ref(value);
    const bool session = ref && use_session && context->async_setup.record_codec &&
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
        const fvm_avm2::WorkerGraphCapture capture = {*source, &record->arrays, &record->classes, &record->methods, plans, 0};
        result = fvm_worker_input_write(context, value, &record->bytes, &record->size, 0,
            &record->holds, use_session, &capture);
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
        delete record;
    }
}

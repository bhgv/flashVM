/* Copyright (c) 2026 bhgv
 * [GC:] EN: Carry a detached worker result or an explicit shared-cell reference.
 * RU: Переносить отделённый результат потока либо явную ссылку на общую ячейку.
 */
#include "../core/transfer_resource.hpp"
#include "../avm2/worker_classes.hpp"
#include "../core/execution_work_scope.hpp"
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
    fvm_avm2::WorkerScope returned_class; /* Detached class identity in the launch domain. */
    fvm_detail::vector<fvm_avm2::WorkerArrayBinding> arrays; /* Origin-domain identities outside the wire graph. */


    /* EN: Initialize an empty result with no retained cell or graph.
     * RU: Инициализировать пустой результат без удерживаемой ячейки или графа. */
    FVM_WorkerValue() : bytes(0), size(0), holds(0), cell(0), ref(0)
    {
        returned_class.kind = fvm_avm2::GlobalScope;
        returned_class.index = 0;
        returned_class.fields = 0;
    }
};


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_value_write(FVM_Context *context, const FVM_Value *value, FVM_WorkerValue **out,
                                bool use_session, const FVM_AVM2Movie *source)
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
    else if (source && fvm_avm2::describe_worker_class(*source, *value, record->returned_class))
    {
        result = FVM_OK;
    }
    else if (source)
    {
        const fvm_avm2::WorkerArrayCapture capture = {*source, &record->arrays};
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
                                 FVM_AVM2Movie *target)
{
    if (!context || !record || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (record->cell)
    {
        return fvm_local_ref_import(context, record->cell, out);
    }
    if (record->returned_class.kind != fvm_avm2::GlobalScope)
    {
        FVM_ExecutionWorkScope work(context);
        return target ? fvm_avm2::read_worker_result_class(*target, record->returned_class, work, *out) : FVM_UNSUPPORTED;
    }
    if (!record->arrays.empty())
    {
        if (!target)
        {
            return FVM_UNSUPPORTED;
        }
        const fvm_avm2::WorkerArrayRestore restore = {*target, record->arrays};
        const FVM_Result ready = restore.prepare_result_classes();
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

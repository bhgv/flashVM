/* Copyright (c) 2026 bhgv
 * [GC:] EN: Carry a detached worker result or an explicit shared-cell reference.
 * RU: Переносить отделённый результат потока либо явную ссылку на общую ячейку.
 */
#include "../core/transfer_resource.hpp"
#include "../core/object_root_scope.hpp"
#include "variable_refs.hpp"
#include "flashvm/serialization.h"
#include <new>


/* EN: Own graph bytes with local handle leases, or a one-use Styx reference record.
 * RU: Владеть байтами графа с локальными дескрипторами либо одноразовой записью Styx. */
struct FVM_WorkerValue
{
    unsigned char *bytes;   /* Copied graph without heap pointers. */
    size_t size;            /* Length of bytes. */
    void *holds;            /* Local handles, retained while the graph is in transit. */
    FVM_WorkerRecord *ref;  /* Explicit live reference with a session enrollment. */
};


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_value_write(FVM_Context *context, const FVM_Value *value, FVM_WorkerValue **out)
{
    if (!context || !out || fvm_validate_value(context, value) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope root(context, value->type == FVM_VALUE_OBJECT ? value->object : 0);
    FVM_WorkerValue *record = new (std::nothrow) FVM_WorkerValue();
    if (!record)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = fvm_is_variable_ref(value) ?
        fvm_worker_record_write(context, value, &record->ref) :
        fvm_worker_input_write(context, value, &record->bytes, &record->size, 0, &record->holds);
    if (result != FVM_OK)
    {
        fvm_worker_value_free(record);
        return result;
    }
    *out = record;
    return FVM_OK;
}


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_value_read(FVM_Context *context, const FVM_WorkerValue *record, FVM_Value *out)
{
    if (!context || !record || !out)
    {
        return FVM_INVALID_ARGUMENT;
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
        fvm_worker_input_free(record->holds);
        fvm_serialized_free(record->bytes);
        delete record;
    }
}

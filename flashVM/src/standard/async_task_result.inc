/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read asynchronous results on the owner and retain their restored objects.
 * RU: Читать результаты задач у владельца и удерживать восстановленные объекты.
 */

static const unsigned long async_result_slot = 0; /* Private indexed root inside an AS3 task wrapper. */


/* [GC:] EN: Consume the transferred object once after the worker finishes.
 * Keep the resulting object reachable for poll and onDone, or remember the failure.
 * RU: Один раз принять объект после завершения потока. Удержать объект для
 * poll и onDone либо запомнить ошибку передачи. */
static void restore_task_result(FVM_Context *context, FVM_AsyncTask *task)
{
    collect_worker(task);
    FVM_ObjectRootScope retained(context, task->handle);
    FVM_Value value;
    FVM_Result status = task->output_status;
    const bool pending = context->exception_pending || context->fault_pending;
    task->restoring_result = true;
    if (status == FVM_OK)
    {
        /* [GC:] The task wrapper retains the exact domain of its callable.
         * RU: Обёртка удерживает точный домен функции запуска. */
        const FVM_Value &domain = task->handle->resource_result;
        FVM_AVM2Movie *movie = domain.type == FVM_VALUE_OBJECT ? fvm_avm2_domain_plan(domain.object) : 0;
        try
        {
            status = fvm_worker_value_read(context, task->object_result, &value, movie);
        }
        catch (const std::bad_alloc &)
        {
            status = FVM_OUT_OF_MEMORY;
        }
    }
    if (status == FVM_OK)
    {
        status = value.type == FVM_VALUE_OBJECT && value.object ?
            fvm_table_set_index(context, task->handle, async_result_slot, &value) : FVM_ERROR;
    }
    if (status == FVM_OK)
    {
        task->output = value;
    }
    else if (!pending && (context->exception_pending || context->fault_pending))
    {
        fvm_exception_clear(context);
    }
    fvm_worker_value_free(task->object_result);
    task->object_result = 0;
    task->output_status = status;
    task->restoring_result = false;
}


/* [GC:] EN: Return one status snapshot. Completed AS3 object results are restored
 * in this context, where the wrapper holds them until it is collected.
 * RU: Вернуть снимок состояния. Готовые объекты AS3 восстанавливаются в этом
 * контексте и удерживаются обёрткой до её сборки. */
static FVM_Result poll_task(FVM_Context *context, FVM_Object *, unsigned count,
                            const FVM_Value *, FVM_Value *out, void *userdata)
{
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_AsyncTask *task = static_cast<FVM_AsyncTask *>(userdata);
    const bool done = !worker_running(task);
    if (done && task->object_result)
    {
        restore_task_result(context, task);
    }
    FVM_Value result = task->output;
    FVM_Result completed = task->exchange_status;
    if (completed == FVM_OK)
    {
        completed = done ? (task->worker ? fvm_worker_result(task->worker, &result) : task->output_status) :
            FVM_NOT_FOUND;
    }
    if (completed != FVM_OK)
    {
        fvm_value_undefined(&result);
    }
    FVM_Object *snapshot = 0;
    FVM_Result status = fvm_object_create(context, &snapshot);
    if (status != FVM_OK)
    {
        return status;
    }
    const bool avm2 = task->handle->resource_kind == FVM_RESOURCE_AVM2_ASYNC_TASK;
    if (avm2)
    {
        snapshot->resource_kind = FVM_RESOURCE_AVM2_ASYNC_RESULT;
    }
    FVM_ObjectRootScope keep(context, snapshot);
    FVM_Value field;
    fvm_value_boolean(&field, done);
    status = fvm_object_set(context, snapshot, "done", &field);
    if (status == FVM_OK)
    {
        fvm_value_number(&field, completed);
        status = fvm_object_set(context, snapshot, "status", &field);
    }
    if (status == FVM_OK)
    {
        /* TaskResult.value contains a Ref operand unchanged, like a typed AS3 slot. */
        if (avm2 && fvm_is_variable_ref(&result))
        {
            try
            {
                snapshot->properties["value"] = result;
            }
            catch (const std::bad_alloc &)
            {
                status = FVM_OUT_OF_MEMORY;
            }
        }
        else
        {
            status = fvm_object_set(context, snapshot, "value", &result);
        }
    }
    if (status == FVM_OK)
    {
        *out = fvm_movieclip_storage::object(snapshot);
    }
    return status;
}

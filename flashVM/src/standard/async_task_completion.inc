/* Copyright (c) 2026 bhgv
 * EN: Keep a completion subscription in the task wrapper and deliver it on its owner.
 * RU: Хранить подписку на завершение в обёртке задачи и доставлять её владельцу.
 */

/* [GC:] A dropped wrapper and a callback that captures it can collect together.
 * Обёртка и захвативший её колбэк могут быть собраны вместе. */
static const char completion_key[] = "__asyncCompletion";


/* [GC:] EN: Post the result to owner timers. The exchange already roots the wrapper.
 * RU: Передать результат таймерам владельца. Обёртка удерживается при обмене. */
static FVM_Result post_completion(FVM_Context *context, FVM_AsyncTask *task)
{
    if (task->handle->properties.find(completion_key) == task->handle->properties.end())
    {
        return FVM_OK;
    }
    if (task->handle->resource_kind == FVM_RESOURCE_AVM2_ASYNC_TASK &&
        !fvm_avm2::loader_scope_active(task->handle->resource_result.object))
    {
        task->handle->properties.erase(completion_key);
        return FVM_OK;
    }
    FVM_Value snapshot;
    FVM_Result status = poll_task(context, task->handle, 0, 0, &snapshot, task);
    const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator callback =
        task->handle->properties.find(completion_key);
    if (callback == task->handle->properties.end() || callback->second.type != FVM_VALUE_OBJECT)
    {
        return status;
    }
    if (status == FVM_OK)
    {
        unsigned long id;
        status = fvm_async_post(context, callback->second.object, 1, &snapshot, &id);
    }
    if (status == FVM_OK)
    {
        task->handle->properties.erase(completion_key);
    }
    return status;
}


/* [GC:] EN: Replace the pending completion callback, or clear it with null.
 * RU: Заменить ожидающий колбэк завершения или снять его через null. */
static FVM_Result on_done(FVM_Context *context, FVM_Object *, unsigned count,
                          const FVM_Value *args, FVM_Value *out, void *userdata)
{
    if (count != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_AsyncTask *task = static_cast<FVM_AsyncTask *>(userdata);
    FVM_Object *handle = task->handle;
    fvm_value_undefined(out);
    if (args[0].type == FVM_VALUE_NULL)
    {
        handle->properties.erase(completion_key);
        return FVM_OK;
    }
    if (args[0].type != FVM_VALUE_OBJECT || !args[0].object ||
        (args[0].object->resource_kind != FVM_RESOURCE_SCRIPT_FUNCTION &&
         args[0].object->resource_kind != FVM_RESOURCE_NATIVE_FUNCTION &&
         args[0].object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = fvm_object_set(context, handle, completion_key, args);
    if (status == FVM_OK)
    {
        if (!task->linked)
        {
            link_task(context, task);
        }
        if (task->setup.notify)
        {
            task->setup.notify(task->setup.state);
        }
    }
    return status;
}

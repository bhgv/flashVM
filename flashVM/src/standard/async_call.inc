/* Copyright (c) 2026 bhgv
 * EN: Start an ordinary ActionScript callable from a detached call statement.
 * RU: Запустить обычную функцию ActionScript оператором отделённого вызова.
 */


/* [GC:] EN: Launch the ordinary callable with arguments evaluated on the caller.
 * RU: Запустить обычную функцию с аргументами, вычисленными у вызывающего. */
FVM_Result fvm_builtin_async_call(FVM_Context *context, FVM_Object *, unsigned count,
                                 const FVM_Value *args, FVM_Value *out, void *)
{
    if (count != 2 || args[0].type != FVM_VALUE_OBJECT || !args[0].object ||
        args[1].type != FVM_VALUE_OBJECT || !args[1].object ||
        args[1].object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value length;
    FVM_Result status = fvm_object_get(context, args[1].object, "length", &length);
    if (status != FVM_OK)
    {
        return status;
    }
    if (length.type != FVM_VALUE_NUMBER || !(length.number >= 0 && length.number <= FVM_WORKER_FUNCTION_INPUTS))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned size = static_cast<unsigned>(length.number);
    FVM_ExecutionRoots values(context, FVM_WORKER_FUNCTION_INPUTS + 3);
    for (unsigned i = 0; i < size; ++i)
    {
        status = fvm_table_get_index(context, args[1].object, i, &values.values[i]);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_Object *function = args[0].object;
    FVM_Value &names = values.values[FVM_WORKER_FUNCTION_INPUTS];
    status = fvm_object_get(context, function, "__asincCaptures", &names);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Object *binding = NULL;
    if (names.type == FVM_VALUE_STRING)
    {
        FVM_Value &entry = values.values[FVM_WORKER_FUNCTION_INPUTS + 1];
        FVM_Value &capture = values.values[FVM_WORKER_FUNCTION_INPUTS + 2];
        status = detach_entry(context, function, &names, &entry, &capture);
        if (status != FVM_OK)
        {
            return status;
        }
        function = entry.object;
        binding = capture.object;
    }
    return start_task(context, function, size, &values.values[0], out, binding, true, true);
}

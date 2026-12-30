/* Copyright (c) 2026 bhgv
 * EN: Adapt paired terminal commands to retained Test and Debug handles.
 * RU: Связать команды парного терминала с удержанными дескрипторами Test и Debug.
 */


/* [GC:] EN: Dispatch only a native preview operation rooted on the supplied guest handle.
 * RU: Вызвать только штатную операцию предпросмотра или отладки данного дескриптора. */
FVM_Result preview_command(FVM_Context *owner, unsigned argc, const FVM_Value *args,
    unsigned operands, const char *name, FVM_NativeFunction expected, FVM_Value *out,
    bool *debug_guest = NULL)
{
    if (argc != operands + 1 || args[0].type != FVM_VALUE_OBJECT || !args[0].object ||
        args[0].object->owner != owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeEntry entry;
    FVM_Object *handle = args[0].object;
    if (fvm_lookup_native_method(handle, name, &entry) != FVM_OK ||
        entry.root != handle || !entry.callback ||
        (entry.callback != expected && entry.callback != fvm_paired_debug_movie_callback(name)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (debug_guest)
    {
        *debug_guest = entry.callback != expected;
    }
    return entry.callback(owner, handle, operands, args + 1, out, entry.userdata);
}


/* EN: Poll the retained isolated guest from the paired AS3 owner's turn.
 * RU: Опросить сохранённого гостя из такта владельца AS3. */
FVM_Result terminal_tick(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    FVM_Value running;
    bool debug_guest;
    FVM_Result result = preview_command(owner, argc, args, 0, "tick", tick, &running, &debug_guest);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!debug_guest && (running.type != FVM_VALUE_BOOLEAN || !running.boolean))
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_NULL;
        return FVM_OK;
    }

    const char *const fields[] = {"rate", "revision", "image", "output", "debugStop",
        "debugLine", "debugText", 0, "debugUnit", "debugPointAck", "debugPointStatus", "debugTasks"};
    const size_t count = debug_guest ? sizeof(fields) / sizeof(*fields) : 4;
    FVM_Value values[sizeof(fields) / sizeof(*fields)];
    for (size_t field = 0; field < count; ++field)
    {
        FVM_Value &value = values[field];
        if (!fields[field])
        {
            value = running;
            continue;
        }
        result = fvm_object_get(owner, args[0].object, fields[field], &value);
        if (result != FVM_OK && result != FVM_NOT_FOUND)
        {
            return result;
        }
        if (result == FVM_NOT_FOUND || value.type == FVM_VALUE_UNDEFINED)
        {
            if (field <= 1 || field == 4 || field == 5 || (field > 7 && field < 11))
            {
                fvm_value_number(&value, 0);
            }
            else
            {
                fvm_value_undefined(&value);
                value.type = FVM_VALUE_NULL;
            }
        }
    }
    return fvm_exec_literal_array(owner, count, values, out);
}


/* EN: Request guest cancellation through the preview mailbox and return immediately.
 * RU: Запросить отмену гостя через почтовый ящик и сразу вернуть управление. */
FVM_Result terminal_close(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 0, "close", close, out);
}


/* EN: Forward a guest-local pointer transition using its existing mailbox.
 * RU: Передать событие указателя в координатах гостя через штатный почтовый ящик. */
FVM_Result terminal_pointer(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 3, "pointer", pointer, out);
}


/* EN: Submit a control and the acknowledged stop token to the exact debug guest.
 * RU: Передать команду и подтверждённый номер остановки конкретному гостю отладки. */
FVM_Result terminal_control(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 2, "control", 0, out);
}


/* EN: Queue a source point on the caller's rooted debug guest with unit and line operands.
 * RU: Поставить точку исходника в очередь удерживаемого гостя по номеру модуля и строки. */
FVM_Result terminal_source_point(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    const unsigned operands = argc == 5 ? 4 : 3;
    return preview_command(owner, argc, args, operands, "point", 0, out);
}


/* EN: Fetch one bounded Watch page from the exact retained guest and stop in query.
 * RU: Прочитать ограниченную страницу Watch у указанного гостя на остановке из query. */
FVM_Result terminal_watch_page(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 1, "pollWatchPage", 0, out);
}


/* EN: Select a live debugger task by the ID from the last copied task list.
 * RU: Выбрать живую задачу по ID из последнего снимка списка задач. */
FVM_Result terminal_select_task(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 1, "selectTask", 0, out);
}


/* EN: Request replacement of a scalar belonging to the displayed timeline stop.
 * RU: Запросить замену скаляра, принадлежащего показанной остановке таймлайна. */
FVM_Result terminal_watch_value(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    return preview_command(owner, argc, args, 5, "pollWatchValue", 0, out);
}


/* EN: Return the platform's monotonic clock in milliseconds for preview pacing.
 * RU: Вернуть монотонное время платформы в миллисекундах для тактов предпросмотра. */
FVM_Result terminal_clock(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *)
{
    double now = 0;
    if (argc || !fvm_port_monotonic_ms(&now))
    {
        return FVM_ERROR;
    }
    fvm_value_number(out, now);
    return FVM_OK;
}

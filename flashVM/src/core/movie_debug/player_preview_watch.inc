/* Copyright (c) 2026 bhgv
 * EN: Copy explicit Watch pages from a paused guest or one of its workers.
 * RU: Копировать запрошенные страницы Watch у остановленного гостя или его потока.
 */


/* EN: Request a page for query under the movie latch, copying the guest's reply to out.
 * RU: Запросить страницу query под замком фильма и скопировать ответ гостя в out. */
bool timeline_watch(MovieDebug &movie, const FVM_DebugWatchQuery &query, FVM_DebugWatchPage &out)
{
    bool accepted = false;
    fvm_port_sync_lock(movie.sync);
    if (!movie.cancel && movie.command == MovieIdle && movie.sample.stopped && movie.sample.stop == query.stop &&
        !movie.watch.pending && fvm_debug_task_command(movie.tasks, FVM_DEBUG_TASK_IDLE, 0, &query.task) < 0)
    {
        movie.watch.query = query;
        movie.watch.pending = 1;
        movie.watch.accepted = 0;
        fvm_port_sync_signal_all(movie.sync);
        while (!movie.cancel && movie.command == MovieIdle && movie.watch.pending &&
            movie.sample.stopped && movie.sample.stop == query.stop)
        {
            fvm_port_sync_wait(movie.sync);
        }
        accepted = !movie.cancel && movie.command == MovieIdle && movie.sample.stopped && movie.sample.stop == query.stop &&
            !movie.watch.pending && movie.watch.accepted;
        if (accepted)
        {
            out = movie.watch.page;
        }
        if (!movie.watch.pending)
        {
            movie.watch.query.stop = 0;
        }
    }
    fvm_port_sync_unlock(movie.sync);
    return accepted;
}


/* EN: Return a copied page, true when a polled request is still in flight, or false on refusal.
 * RU: Вернуть копию страницы, true при незавершённом опросе либо false при отказе. */
FVM_Result read_watch(FVM_Context *owner, MovieDebug &movie, unsigned argc, const FVM_Value *args,
    FVM_Value *out, bool poll)
{
    FVM_DebugWatchQuery query;
    FVM_DebugWatchPage page;
    fvm_value_boolean(out, false);
    if (argc != 1 || args[0].type != FVM_VALUE_STRING ||
        !fvm_debug_watch_query(&query, args[0].string, fvm_value_string_size(args)))
    {
        return FVM_OK;
    }
    FVM_WatchExchange status = FVM_WATCH_REFUSED;
    if (!poll)
    {
        const bool accepted = query.task ? fvm_debug_tasks_watch(movie.tasks, &query, &page) != 0 :
            timeline_watch(movie, query, page);
        status = accepted ? FVM_WATCH_READY : FVM_WATCH_REFUSED;
    }
    else if (query.task)
    {
        status = fvm_debug_tasks_poll_watch(movie.tasks, query, page);
    }
    else
    {
        fvm_port_sync_lock(movie.sync);
        if (!movie.cancel && movie.command == MovieIdle && movie.sample.stopped && movie.sample.stop == query.stop &&
            fvm_debug_task_command(movie.tasks, FVM_DEBUG_TASK_IDLE, 0, &query.task) < 0)
        {
            status = fvm_debug_watch_exchange(movie.watch, movie.sync, query, page);
        }
        fvm_port_sync_unlock(movie.sync);
    }
    if (status == FVM_WATCH_PENDING)
    {
        fvm_value_boolean(out, true);
    }
    else if (status == FVM_WATCH_READY)
    {
        char bytes[FVM_DEBUG_WATCH_HEADER_MAX + FVM_DEBUG_WATCH_PAGE_MAX];
        size_t used = fvm_debug_watch_page_text(&query, &page, bytes, sizeof(bytes));
        if (used)
        {
            return fvm_native_result(owner, fvm_value_string_bytes(out, bytes, used), out);
        }
    }
    return FVM_OK;
}


/* EN: Retain the standalone request/reply method for direct host clients.
 * RU: Сохранить прямой синхронный вызов для самостоятельных клиентов хоста. */
FVM_Result watch_page(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    return read_watch(owner, *static_cast<MovieDebug *>(borrowed), argc, args, out, false);
}


/* EN: Submit or poll a page on an IDE owner without waiting for VM work.
 * RU: Отправить запрос или опросить страницу из IDE без ожидания VM. */
FVM_Result poll_watch_page(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    return read_watch(owner, *static_cast<MovieDebug *>(borrowed), argc, args, out, true);
}


/* EN: Compare exact edit identities and bytes, ignoring mutable status flags.
 * RU: Сравнить точные идентификаторы и байты, оставив в стороне флаги обработки. */
bool same_edit(const MovieValueEdit &left, const MovieValueEdit &right)
{
    return left.stop == right.stop && left.parent == right.parent && left.kind == right.kind &&
        left.name_size == right.name_size && left.value_size == right.value_size &&
        !std::memcmp(left.name, right.name, left.name_size) && !std::memcmp(left.value, right.value, left.value_size);
}


/* EN: Submit or receive a bounded edit. For polling callers null means in flight.
 * RU: Отправить правку или получить ответ. При опросе null означает, что правка выполняется. */
FVM_Result edit_watch(MovieDebug &movie, unsigned argc, const FVM_Value *args, FVM_Value *out, bool poll)
{
    MovieValueEdit edit = {};
    fvm_value_boolean(out, false);
    if (argc != 5 || args[0].type != FVM_VALUE_NUMBER || args[1].type != FVM_VALUE_STRING ||
        args[2].type != FVM_VALUE_NUMBER || args[3].type != FVM_VALUE_STRING ||
        args[4].type != FVM_VALUE_STRING || !(args[0].number >= 1 && args[0].number <= 4294967295.0) ||
        !(args[2].number >= 0 && args[2].number <= FVM_DEBUG_WATCH_OBJECTS) ||
        fvm_value_string_size(args + 1) != 1)
    {
        return FVM_OK;
    }
    edit.stop = static_cast<unsigned long>(args[0].number);
    edit.parent = static_cast<unsigned long>(args[2].number);
    edit.kind = args[1].string[0];
    edit.name_size = fvm_value_string_size(args + 3);
    edit.value_size = fvm_value_string_size(args + 4);
    if (edit.stop != args[0].number || edit.parent != args[2].number ||
        (edit.kind != 'f' && edit.kind != 'o') || (edit.kind == 'f' && edit.parent >= FVM_DEBUG_FRAMES_MAX) ||
        !edit.name_size || edit.name_size >= sizeof(edit.name) || edit.value_size >= sizeof(edit.value) ||
        std::memchr(args[3].string, 0, edit.name_size) || std::memchr(args[4].string, 0, edit.value_size))
    {
        return FVM_OK;
    }
    std::memcpy(edit.name, args[3].string, edit.name_size);
    std::memcpy(edit.value, args[4].string, edit.value_size);
    fvm_port_sync_lock(movie.sync);
    const unsigned long timeline = 0;
    if (!movie.cancel && movie.command == MovieIdle && movie.sample.stopped &&
        fvm_debug_task_command(movie.tasks, FVM_DEBUG_TASK_IDLE, 0, &timeline) < 0)
    {
        const bool same = poll && same_edit(movie.edit, edit);
        if (same || (movie.sample.stop == edit.stop && !movie.edit.pending))
        {
            if (!same)
            {
                movie.edit = edit;
                movie.edit.pending = true;
                fvm_port_sync_signal_all(movie.sync);
            }
            if (poll && movie.edit.pending)
            {
                fvm_value_undefined(out);
                out->type = FVM_VALUE_NULL;
            }
            else
            {
                while (!movie.cancel && movie.command == MovieIdle && movie.edit.pending && movie.sample.stopped)
                {
                    fvm_port_sync_wait(movie.sync);
                }
                fvm_value_boolean(out, !movie.cancel && !movie.edit.pending && movie.edit.accepted);
                if (!movie.edit.pending)
                {
                    movie.edit.stop = 0;
                }
            }
        }
    }
    fvm_port_sync_unlock(movie.sync);
    return FVM_OK;
}


/* EN: Retain the standalone edit call for direct host clients.
 * RU: Сохранить прямую синхронную запись для самостоятельных клиентов хоста. */
FVM_Result watch_value(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    return edit_watch(*static_cast<MovieDebug *>(borrowed), argc, args, out, false);
}


/* EN: Submit or poll a write from the IDE without waiting for the guest.
 * RU: Отправить правку или опросить результат в IDE без ожидания гостя. */
FVM_Result poll_watch_value(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    return edit_watch(*static_cast<MovieDebug *>(borrowed), argc, args, out, true);
}

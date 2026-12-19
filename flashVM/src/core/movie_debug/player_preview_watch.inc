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
        for (unsigned int attempt = 0; attempt < 2 && movie.watch.pending && movie.sample.stopped; ++attempt)
        {
            fvm_port_sync_wait_ms(movie.sync, 25);
        }
        accepted = movie.sample.stopped && movie.sample.stop == query.stop &&
            !movie.watch.pending && movie.watch.accepted;
        if (accepted)
        {
            out = movie.watch.page;
        }
    }
    fvm_port_sync_unlock(movie.sync);
    return accepted;
}


/* EN: Accept one counted query string from the AS handle and return copied text or false.
 * RU: Принять строку запроса с длиной от AS и вернуть текст-копию либо false. */
FVM_Result watch_page(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    FVM_DebugWatchQuery query;
    FVM_DebugWatchPage page;
    fvm_value_boolean(out, false);
    if (argc != 1 || args[0].type != FVM_VALUE_STRING ||
        !fvm_debug_watch_query(&query, args[0].string, fvm_value_string_size(args)))
    {
        return FVM_OK;
    }
    const bool accepted = query.task ? fvm_debug_tasks_watch(movie.tasks, &query, &page) != 0 :
        timeline_watch(movie, query, page);
    if (accepted)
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


/* EN: Send a bounded value edit to the paused timeline and wait for its owner to acknowledge it.
 * RU: Отправить ограниченную правку остановленному таймлайну и дождаться ответа владельца. */
FVM_Result watch_value(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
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
        movie.sample.stop == edit.stop && !movie.edit.pending &&
        fvm_debug_task_command(movie.tasks, FVM_DEBUG_TASK_IDLE, 0, &timeline) < 0)
    {
        movie.edit = edit;
        movie.edit.pending = true;
        fvm_port_sync_signal_all(movie.sync);
        for (unsigned attempt = 0; attempt < 4 && movie.edit.pending && movie.sample.stopped; ++attempt)
        {
            fvm_port_sync_wait_ms(movie.sync, 25);
        }
        fvm_value_boolean(out, !movie.edit.pending && movie.edit.accepted);
        movie.edit.pending = false;
    }
    fvm_port_sync_unlock(movie.sync);
    return FVM_OK;
}

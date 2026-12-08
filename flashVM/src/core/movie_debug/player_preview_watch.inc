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

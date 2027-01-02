/* Copyright (c) 2026 bhgv
 * EN: Handle debugger requests in the stopped guest.
 * RU: Выполнять запросы отладчика в остановленном госте.
 */


/* EN: Copy locals and stack at a stop before exposing its token. Keep the last
 * completed raster, because the renderer may run getters and alter the stopped context.
 * RU: Скопировать локальные значения и стек перед публикацией номера остановки.
 * Оставить последний готовый растр: отрисовка может вызвать getter и изменить VM. */
FVM_Result breakpoint(FVM_Context *context, const FVM_DebugBreakpoint *point, void *borrowed)
{
    Session &session = *static_cast<Session *>(borrowed);
    MovieDebug &movie = session.movie;
    if (session.enter_source)
    {
        session.enter_source = false;
        if (!point->line && fvm_debug_step_source(context, 0) == FVM_OK)
        {
            return FVM_OK;
        }
    }
    FVM_DebugSourcePosition source;
    const bool mapped = point->line && fvm_debug_current_source(context, &source) == FVM_OK;
    FVM_DebugSnapshot copied = {};
    FVM_DebugWatchIndex index;
    copied.stop = fvm_debug_stop_id(movie.tasks);
    if (!copied.stop || !fvm_debug_capture_snapshot(&copied, context, point, &index))
    {
        return FVM_ERROR;
    }
    copied.stopped = 1;
    fvm_detail::vector<char> scene_rows;
    fvm_detail::vector<unsigned char> scene_pixels;
    const bool settled = settle_motion(session);
    session.guest.reset_motion();
    const bool lost_focus = session.scene.stopped(session.guest);
    if ((lost_focus && session.scene.draw(session.guest) == FVM_OK) || settled)
    {
        changed_pixels(session, scene_pixels);
    }
    session.scene.encode(scene_rows);
    fvm_port_sync_lock(movie.sync);
    movie.sample = copied;
    movie.watch.pending = 0;
    movie.watch.query.stop = 0;
    movie.source_unit = mapped ? source.module_id : 0;
    if (mapped && !movie.source_unit)
    {
        movie.source_unit = movie.abc.unit(source.source, source.source_size);
        if (!movie.source_unit && movie.symbols.empty() && movie.start_at_source &&
            source.source_size == sizeof(FVM_ABC_IDE_SOURCE) - 1 &&
            !std::memcmp(source.source, FVM_ABC_IDE_SOURCE, source.source_size))
        {
            movie.source_unit = 1;
        }
    }
    movie.source_line = mapped ? source.line : 0;
    movie.command = MovieIdle;
    copy_trace(session);
    commit_scene(session, scene_rows, scene_pixels);
    fvm_paired_debug_notice(movie);
    while (!movie.cancel)
    {
        apply_point(session);
        apply_scene(session);
        if (movie.cancel || movie.command != MovieIdle)
        {
            break;
        }
        if (movie.watch.pending)
        {
            fvm_debug_watch_answer(context, index, movie.watch, movie.sync);
            fvm_paired_debug_notice(movie);
        }
        if (movie.cancel || movie.command != MovieIdle)
        {
            break;
        }
        if (movie.edit.pending)
        {
            FVM_DebugSnapshot updated = {};
            const MovieValueEdit edit = movie.edit;
            const bool same_stop = edit.stop == movie.sample.stop;
            fvm_port_sync_unlock(movie.sync);
            if (same_stop)
            {
                updated.stop = fvm_debug_stop_id(movie.tasks);
            }
            const bool accepted = updated.stop && apply_value_edit(context, index, edit);
            if (accepted)
            {
                fvm_debug_watch_release(&index);
                std::memset(&index, 0, sizeof(index));
                if (!fvm_debug_capture_snapshot(&updated, context, point, &index))
                {
                    updated.length = 0;
                }
                updated.stopped = 1;
            }
            fvm_port_sync_lock(movie.sync);
            movie.edit.accepted = accepted;
            movie.edit.pending = false;
            if (accepted)
            {
                movie.sample = updated;
            }
            fvm_port_sync_signal_all(movie.sync);
            fvm_paired_debug_notice(movie);
        }
        if (!movie.cancel && movie.command == MovieIdle && !movie.point.pending &&
            !movie.scene_input.pending && !movie.edit.pending && !movie.watch.pending)
        {
            fvm_port_sync_wait(movie.sync);
        }
    }
    const bool closing = movie.cancel;
    const MovieCommand command = movie.command;
    movie.sample.stopped = 0;
    fvm_port_sync_signal_all(movie.sync);
    movie.command = MovieIdle;
    fvm_paired_debug_notice(movie);
    fvm_port_sync_unlock(movie.sync);
    fvm_debug_watch_release(&index);
    return closing ? FVM_ERROR : resume(session, command);
}

/* Copyright (c) 2026 bhgv
 * EN: Publish copied frames and stops to the debugger UI.
 * RU: Передавать отладчику копии кадров и остановок.
 */


/* EN: Publish a number on the editor's exact guest handle.
 * RU: Опубликовать числовое поле дескриптора редактора. */
FVM_Result number(FVM_Context *context, FVM_Object *handle, const char *name, double value)
{
    FVM_Value field;
    fvm_value_number(&field, value);
    return fvm_object_set(context, handle, name, &field);
}


/* EN: Poll without inspecting the guest heap. Hold the latch only for native copies.
 * RU: Опросить без чтения кучи гостя. Держать блокировку только на время нативных копий. */
FVM_Result poll(FVM_Context *owner, FVM_Object *handle, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *borrowed)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    fvm_detail::vector<unsigned char> pixels;
    fvm_detail::vector<char> scene_info;
    char trace[FVM_PAIRED_TRACE_BYTES];
    size_t trace_size = 0;
    fvm_port_sync_lock(movie.sync);
    const bool alive = !movie.cancel && !movie.failed;
    const bool ready = movie.ready;
    const char *failure = movie.failure;
    FVM_DebugTaskView tasks;
    fvm_debug_tasks_read(movie.tasks, &tasks);
    const char timeline = movie.sample.stopped ? 's' : movie.command == MoviePause ? 'p' : 'r';
    const FVM_DebugSnapshot &copied = tasks.selected ? tasks.stop : movie.sample;
    unsigned long unit = tasks.selected ? tasks.unit : movie.source_unit;
    if (tasks.selected && !unit && tasks.abc_source[0])
    {
        unit = movie.abc.unit(tasks.abc_source, std::strlen(tasks.abc_source));
    }
    const unsigned long line = tasks.selected ? tasks.line : movie.source_line;
    const FVM_DebugSnapshot sample = copied;
    const MoviePoint point = movie.point;
    const unsigned long frame = movie.frame;
    const double rate = movie.rate;
    const unsigned width = movie.width;
    const unsigned height = movie.height;
    const unsigned long trace_revision = movie.trace_revision;
    const unsigned long scene_revision = movie.scene_revision;
    const unsigned long scene_ack = movie.scene_ack;
    if (scene_revision != movie.seen_scene)
    {
        try
        {
            scene_info = movie.scene_info;
        }
        catch (const std::bad_alloc &)
        {
            fvm_port_sync_unlock(movie.sync);
            return FVM_OUT_OF_MEMORY;
        }
    }
    if (trace_revision != movie.seen_trace)
    {
        trace_size = movie.trace_size;
        std::memcpy(trace, movie.trace, trace_size);
    }
    if (alive)
    {
        pixels.swap(movie.pixels);
    }
    fvm_port_sync_unlock(movie.sync);

    FVM_Result result = fvm_debug_asset_poll(owner, handle, movie);
    if (result == FVM_OK && trace_revision != movie.seen_trace)
    {
        result = fvm_paired_movie_text(owner, handle, "output", trace, trace_size);
        if (result == FVM_OK)
        {
            movie.seen_trace = trace_revision;
        }
    }
    if (result == FVM_OK && !pixels.empty())
    {
        result = fvm_paired_movie_pixels(owner, handle, width, height, pixels);
    }
    if (result == FVM_OK && scene_revision != movie.seen_scene)
    {
        result = fvm_paired_movie_text(owner, handle, "debugScene", scene_info.begin(), scene_info.size());
        if (result == FVM_OK)
        {
            result = number(owner, handle, "debugSceneRevision", scene_revision);
            movie.seen_scene = scene_revision;
        }
    }
    if (result == FVM_OK && scene_ack != movie.seen_scene_ack)
    {
        result = number(owner, handle, "debugSceneAck", scene_ack);
        if (result == FVM_OK)
        {
            movie.seen_scene_ack = scene_ack;
        }
    }
    if (result == FVM_OK && ready)
    {
        result = number(owner, handle, "frame", frame);
    }
    if (result == FVM_OK && rate != movie.seen_rate)
    {
        result = number(owner, handle, "rate", rate);
        if (result == FVM_OK)
        {
            movie.seen_rate = rate;
        }
    }
    if (result == FVM_OK && point.ack)
    {
        result = number(owner, handle, "debugPointStatus", point.status);
        if (result == FVM_OK)
        {
            result = number(owner, handle, "debugPointAck", point.ack);
        }
    }
    if (result == FVM_OK)
    {
        char rows[64 + FVM_ASYNC_MAX_TASKS * 32];
        size_t used = std::sprintf(rows, "%lu\n0 %c", tasks.selected, timeline);
        for (unsigned int i = 0; i < tasks.count; ++i)
        {
            used += std::sprintf(rows + used, "\n%lu %c", tasks.rows[i].id, tasks.rows[i].state);
        }
        result = fvm_paired_movie_text(owner, handle, "debugTasks", rows, used);
    }
    if (result == FVM_OK)
    {
        const char *status = ready ? "Running" : "Starting";
        if (!alive)
        {
            status = failure ? failure : "Movie execution ended";
        }
        if (alive && tasks.selected && !tasks.live)
        {
            status = "Task finished";
        }
        if (sample.stopped)
        {
            status = sample.snapshot;
        }
        const char *static_status = sample.stopped ? 0 : status;
        if (movie.seen_task != tasks.selected || movie.seen_stop != sample.stop ||
            movie.seen_stopped != (sample.stopped != 0) || movie.seen_status != static_status)
        {
            result = fvm_paired_movie_text(owner, handle, "debugText", status,
                sample.stopped ? sample.length : std::strlen(status));
            if (result == FVM_OK)
            {
                result = number(owner, handle, "debugStop", sample.stopped ? sample.stop : 0);
            }
            if (result == FVM_OK)
            {
                result = number(owner, handle, "debugUnit", sample.stopped ? unit : 0);
            }
            if (result == FVM_OK)
            {
                result = number(owner, handle, "debugLine", sample.stopped ? line : 0);
            }
            if (result == FVM_OK)
            {
                movie.seen_task = tasks.selected;
                movie.seen_stop = sample.stop;
                movie.seen_stopped = sample.stopped != 0;
                movie.seen_status = static_status;
            }
        }
    }
    fvm_value_boolean(out, alive && result == FVM_OK);
    return result;
}

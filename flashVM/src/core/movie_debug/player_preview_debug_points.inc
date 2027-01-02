/* Copyright (c) 2026 bhgv
 * EN: Queue source points and select the owning debugger task.
 * RU: Ставить запросы точек исходника в очередь и выбирать поток отладки.
 */

/* EN: Queue a source breakpoint command; the owning VM acknowledges it in tick.
 * RU: Поставить в очередь точку исходника; её владелец подтверждает команду в tick. */
FVM_Result source_point(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    fvm_value_boolean(out, false);
    if ((argc != 3 && argc != 4) || (argc == 4 && args[3].type != FVM_VALUE_STRING) ||
        args[0].type != FVM_VALUE_NUMBER || args[1].type != FVM_VALUE_NUMBER ||
        args[2].type != FVM_VALUE_NUMBER || !(args[0].number >= 1 && args[0].number <= FVM_SWD_COORDINATE_MAX) ||
        !(args[1].number >= 1 && args[1].number <= FVM_SWD_COORDINATE_MAX) ||
        (args[2].number != 0 && args[2].number != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned long unit = static_cast<unsigned long>(args[0].number);
    const unsigned long line = static_cast<unsigned long>(args[1].number);
    if (unit != args[0].number || line != args[1].number)
    {
        return FVM_INVALID_ARGUMENT;
    }
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    fvm_port_sync_lock(movie.sync);
    const bool accepted = !movie.cancel && !movie.failed && !movie.point.pending;
    if (accepted)
    {
        movie.point.unit = unit;
        movie.point.line = line;
        movie.point.enabled = args[2].number != 0;
        movie.point.condition_size = argc == 4 ? fvm_value_string_size(args + 3) : 0;
        if (movie.point.condition_size > FVM_DEBUG_CONDITION_MAX)
        {
            movie.point.status = FVM_INVALID_ARGUMENT;
            ++movie.point.ack;
            fvm_paired_debug_notice(movie);
        }
        else
        {
            if (movie.point.condition_size)
            {
                std::memcpy(movie.point.condition, args[3].string, movie.point.condition_size);
            }
            movie.point.condition[movie.point.condition_size] = 0;
            movie.point.pending = true;
        }
        fvm_port_sync_signal_all(movie.sync);
    }
    fvm_port_sync_unlock(movie.sync);
    fvm_value_boolean(out, accepted);
    return FVM_OK;
}


/* EN: Select a worker by exact numeric ID, or zero for the timeline.
 * RU: Выбрать поток по точному числовому ID либо передать ноль для шкалы времени. */
FVM_Result select_task(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    bool accepted = false;
    if (argc == 1 && args[0].type == FVM_VALUE_NUMBER &&
        args[0].number >= 0 && args[0].number <= 2147483647.0)
    {
        const unsigned long id = static_cast<unsigned long>(args[0].number);
        accepted = args[0].number == id && fvm_debug_task_select(movie.tasks, id);
    }
    fvm_value_boolean(out, accepted);
    return FVM_OK;
}

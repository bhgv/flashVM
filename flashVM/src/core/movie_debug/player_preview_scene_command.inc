/* Copyright (c) 2026 bhgv
 * EN: Validate and enqueue scene browser requests for the debug owner.
 * RU: Проверять запросы дерева сцены и передавать их владельцу отладки.
 */


/* EN: Queue a numeric clip selection or a paused pixel hit test.
 * RU: Поставить в очередь выбор по ID или проверку пикселя на остановке. */
FVM_Result scene_command(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args, FVM_Value *out, void *borrowed)
{
    fvm_value_boolean(out, false);
    if (argc < 2 || argc > 3 || args[0].type != FVM_VALUE_NUMBER || args[1].type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double kind = args[0].number;
    const bool pick = kind == FVM_DEBUG_SCENE_PICK;
    FVM_DebugSceneInput input = {};
    if (pick && argc == 3 && args[2].type == FVM_VALUE_NUMBER &&
        args[1].number >= 0 && args[1].number <= 4096 && args[2].number >= 0 && args[2].number <= 4096)
    {
        input.x = (int)args[1].number;
        input.y = (int)args[2].number;
    }
    else if (argc == 2 && (kind == FVM_DEBUG_SCENE_SELECT || kind == FVM_DEBUG_SCENE_FOCUS) &&
             args[1].number >= 0 && args[1].number <= UINT_MAX)
    {
        input.id = (unsigned long)args[1].number;
        if (input.id != args[1].number)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else
    {
        return FVM_INVALID_ARGUMENT;
    }
    input.kind = static_cast<FVM_DebugSceneCommand>(kind);
    input.pending = true;
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    fvm_port_sync_lock(movie.sync);
    const bool accepted = !movie.cancel && !movie.failed && !movie.scene_input.pending &&
        (!pick || movie.sample.stopped);
    if (accepted)
    {
        movie.scene_input = input;
        fvm_port_sync_signal_all(movie.sync);
    }
    fvm_port_sync_unlock(movie.sync);
    fvm_value_boolean(out, accepted);
    return FVM_OK;
}

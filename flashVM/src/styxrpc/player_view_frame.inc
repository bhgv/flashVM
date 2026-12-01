/* Copyright (c) 2026 bhgv
 * EN: Opt-in presentation revisions for remotely committed scenes.
 * RU: Ревизии отрисовки для сцен, подтверждённых удалённым владельцем.
 */
#define PAIRED_FRAME_REVISION_MAX 4294967295.0 /* Portable uint32 limit in exact AVM1 numbers. */


/* EN: Decode a whole revision; zero selects continuous rendering.
 * RU: Декодировать целую ревизию. Ноль выбирает непрерывную отрисовку. */
static int valid_frame_revision(const FVM_Value *value)
{
    return value->type == FVM_VALUE_NUMBER && value->number >= 0 &&
        value->number <= PAIRED_FRAME_REVISION_MAX && value->number == (unsigned long)value->number;
}


/* EN: Read the current movie's optional revision between owner dispatches.
 * RU: Прочитать необязательную ревизию текущего фильма между обработками владельца. */
static unsigned long input_revision(FVM_Context *c, const char *field)
{
    FVM_Value object, revision;
    if (fvm_get_global(c, "hostInput", &object) == FVM_OK && object.type == FVM_VALUE_OBJECT &&
        fvm_object_get(c, object.object, field, &revision) == FVM_OK && valid_frame_revision(&revision))
    {
        return (unsigned long)revision.number;
    }
    return 0;
}


/* EN: Publish copied presentation metadata. A local drop can also give its
 * snapped screen delta so the worker can finish it with the displayed tiles.
 * RU: Опубликовать метаданные показа. Локальный перенос может передать
 * привязанный экранный сдвиг для завершения по показанным плиткам. */
static FVM_Result publish_frame(FVM_Context *c, FVM_Object *object, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_Result result;
#ifdef FVM_STYXRPC_ASYNC_RASTER
    FVM_PairedView *view = state;
    unsigned long previous;
#else
    (void)state;
#endif
    if ((count != 1 && count != 2 && count != 4) || !valid_frame_revision(args) ||
        (count > 1 && args[1].type != FVM_VALUE_BOOLEAN) ||
        (count == 4 && (args[1].boolean || args[2].type != FVM_VALUE_NUMBER || args[3].type != FVM_VALUE_NUMBER)))
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    previous = count == 4 ? input_revision(c, "sceneRevision") : 0;
#endif
    fvm_value_boolean(out, 1);
    result = input_number(c, object, "frameRevision", args[0].number);
    if (result == FVM_OK && (count == 1 || !args[1].boolean))
    {
        result = input_number(c, object, "sceneRevision", args[0].number);
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    if (result == FVM_OK && count == 4 && previous == view->displayed_scene &&
        view->drag_key && view->drag_released && args[0].number > 0)
    {
        double x = args[2].number;
        double y = args[3].number;
        if (fvm_movie_drag_translation(view->displayed_recording, view->drag_key, x, y,
            &view->drag_dx, &view->drag_dy))
        {
            view->drag_drop_revision = (unsigned long)args[0].number;
            view->drag_drop_x = x;
            view->drag_drop_y = y;
        }
    }
#endif
    return result;
}

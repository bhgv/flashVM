/* Copyright (c) 2026 bhgv
 * EN: Opt-in presentation revisions for remotely committed scenes.
 * RU: Ревизии отрисовки для сцен, подтверждённых удалённым владельцем.
 */
#define PAIRED_FRAME_REVISION_MAX 4294967295.0 /* Portable uint32 limit in exact AVM1 numbers. */
#define PAIRED_FRAME_PANE_MAX 65535U /* Positive pane keys recorded by MovieClip. */
#define PAIRED_CAMERA_COORDINATE_MAX 65536.0 /* Bounds supplied stage coordinates before translation. */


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
 * snapped screen delta. A paint-only update may identify its sole changed
 * pane so the worker can retain the displayed tiles for every other layer.
 * RU: Опубликовать метаданные показа. Перенос может передать экранный сдвиг.
 * Обновление отрисовки может пометить единственную изменившуюся панель. */
static FVM_Result publish_frame(FVM_Context *c, FVM_Object *object, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_Result result;
#ifdef FVM_STYXRPC_ASYNC_RASTER
    FVM_PairedView *view = state;
    unsigned long previous;
    unsigned long shown;
    int was_camera;
    FVM_Value overlay;
#else
    (void)state;
#endif
    if (!count || count > 4 || count == 3 || !valid_frame_revision(args) ||
        (count > 1 && args[1].type != FVM_VALUE_BOOLEAN))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count == 4 && ((!args[1].boolean &&
        (args[2].type != FVM_VALUE_NUMBER || args[3].type != FVM_VALUE_NUMBER)) ||
        (args[1].boolean && (!valid_frame_revision(args + 2) || args[2].number < 1 ||
            args[2].number > PAIRED_FRAME_PANE_MAX || args[3].type != FVM_VALUE_OBJECT))))
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    previous = count == 4 ? input_revision(c, "sceneRevision") : 0;
    was_camera = view->camera_revision != 0;
    shown = count == 4 && args[1].boolean && !was_camera ? input_revision(c, "frameRevision") : 0;
#endif
    fvm_value_boolean(out, 1);
    result = input_number(c, object, "frameRevision", args[0].number);
    if (result == FVM_OK && (count == 1 || !args[1].boolean))
    {
        result = input_number(c, object, "sceneRevision", args[0].number);
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    view->camera_revision = 0;
    view->camera_failed = 0;
    fvm_value_undefined(&overlay);
    if (result == FVM_OK && shown && args[0].number > shown)
    {
        unsigned pane = (unsigned)args[2].number;
        if (pane != view->dirty_pane || shown != view->dirty_through)
        {
            view->dirty_from = shown;
        }
        view->dirty_pane = pane;
        view->dirty_through = (unsigned long)args[0].number;
        overlay = args[3];
    }
    else
    {
        view->dirty_pane = 0;
    }
    if (result == FVM_OK)
    {
        result = fvm_object_set(c, object, "paintOverlay", &overlay);
    }
    if (result == FVM_OK && was_camera)
    {
        fvm_value_undefined(&overlay);
        result = fvm_object_set(c, object, "cameraIndicator", &overlay);
    }
    if (result == FVM_OK && count == 4 && !args[1].boolean && previous == view->displayed_scene &&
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


/* EN: Publish a translation with its current fixed indicator. Retain the hit
 * scene until a full publication and root the indicator on hostInput.
 * RU: Опубликовать сдвиг с текущей неподвижной рамкой. Сохранить сцену ввода
 * до полной публикации. Удерживать рамку в hostInput. */
static FVM_Result publish_camera(FVM_Context *context, FVM_Object *object, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    unsigned long shown;
    FVM_Result result;
    if (count != 4 || !valid_frame_revision(args) ||
        args[1].type != FVM_VALUE_NUMBER || args[2].type != FVM_VALUE_NUMBER || args[3].type != FVM_VALUE_OBJECT ||
        !(args[1].number >= -PAIRED_CAMERA_COORDINATE_MAX && args[1].number <= PAIRED_CAMERA_COORDINATE_MAX &&
          args[2].number >= -PAIRED_CAMERA_COORDINATE_MAX && args[2].number <= PAIRED_CAMERA_COORDINATE_MAX))
    {
        return FVM_INVALID_ARGUMENT;
    }
    shown = input_revision(context, "frameRevision");
    if (args[0].number <= shown)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_object_set(context, object, "cameraIndicator", args + 3);
    if (result == FVM_OK)
    {
        result = input_number(context, object, "frameRevision", args[0].number);
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    if (result == FVM_OK)
    {
        FVM_PairedView *view = state;
        if (!view->camera_revision)
        {
            view->camera_from = shown;
        }
        view->camera_revision = (unsigned long)args[0].number;
        view->camera_x = args[1].number;
        view->camera_y = args[2].number;
        view->dirty_pane = 0;
    }
#else
    (void)state;
#endif
    fvm_value_boolean(out, result == FVM_OK);
    return result;
}

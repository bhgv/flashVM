/* Copyright (c) 2026 bhgv
 * EN: Opt-in presentation revisions for remotely committed scenes.
 * RU: Ревизии отрисовки для сцен, подтверждённых удалённым владельцем.
 */
#define PAIRED_FRAME_REVISION_MAX 4294967295.0 /* Portable uint32 limit in exact AVM1 numbers. */
#define PAIRED_FRAME_PANE_MAX 65535U /* Positive pane keys recorded by MovieClip. */
#define PAIRED_CAMERA_COORDINATE_MAX 65536.0 /* Bounds supplied stage coordinates before translation. */
#define PAIRED_CAMERA_REPAINT_CONTENT 1 /* Content changed while hit geometry stayed valid. */
#define PAIRED_CAMERA_REPAINT_SCENE 2   /* Geometry changed and requires a new hit scene. */


/* EN: Decode a whole revision; zero selects continuous rendering.
 * RU: Декодировать целую ревизию. Ноль выбирает непрерывную отрисовку. */
static int valid_revision_number(double number)
{
    return number >= 0 && number <= PAIRED_FRAME_REVISION_MAX && number == (unsigned long)number;
}


/* EN: Check the script tag before using the common revision range.
 * RU: Проверить тип значения скрипта перед общей проверкой диапазона. */
static int valid_frame_revision(const FVM_Value *value)
{
    return value->type == FVM_VALUE_NUMBER && valid_revision_number(value->number);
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


/* EN: Decode the object's four integral stage edges in the calling context.
 * RU: Прочитать четыре целые границы сцены из объекта в контексте вызова. */
static int frame_edges(FVM_Context *context, FVM_Object *rect, int edges[4])
{
    unsigned i;
    char name[2] = {'0', '\0'};
    for (i = 0; i < 4; ++i)
    {
        FVM_Value value;
        if (fvm_object_get(context, rect, name, &value) != FVM_OK || value.type != FVM_VALUE_NUMBER ||
            !(value.number >= -PAIRED_CAMERA_COORDINATE_MAX && value.number <= PAIRED_CAMERA_COORDINATE_MAX) ||
            value.number != (int)value.number)
        {
            return 0;
        }
        edges[i] = (int)value.number;
        ++name[0];
    }
    return edges[0] < edges[2] && edges[1] < edges[3];
}


/* EN: Publish copied presentation metadata. A local drop can also give its
 * snapped screen delta. A paint-only update can enqueue one pane by key,
 * preserving other queued changes and the displayed tiles. Its optional
 * fifth argument specifies the stage rectangle of a growing preview and
 * permits showing its intermediate images. A sixth argument holds the sweep.
 * RU: Опубликовать метаданные показа. Перенос может передать экранный сдвиг.
 * Обновление отрисовки ставит панель по ключу в очередь, сохраняя другие
 * записи и показанные плитки. Пятый аргумент задаёт область растущего
 * предпросмотра и разрешает показ промежуточных кадров. Шестой задаёт отрезок. */
static FVM_Result publish_frame(FVM_Context *c, FVM_Object *object, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_Result result;
    int edges[4];
#ifdef FVM_STYXRPC_ASYNC_RASTER
    FVM_PairedView *view = state;
    unsigned long previous;
    unsigned long shown;
    int pane_only;
#else
    (void)state;
#endif
    if (!count || count > 6 || count == 3 || !valid_frame_revision(args) ||
        (count > 1 && args[1].type != FVM_VALUE_BOOLEAN))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count >= 5 && (!args[1].boolean || args[4].type != FVM_VALUE_OBJECT ||
        !frame_edges(c, args[4].object, edges)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count == 6 && args[5].type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count >= 4 && ((!args[1].boolean &&
        (args[2].type != FVM_VALUE_NUMBER || args[3].type != FVM_VALUE_NUMBER)) ||
        (args[1].boolean && (!valid_frame_revision(args + 2) || args[2].number < 1 ||
            args[2].number > PAIRED_FRAME_PANE_MAX || args[3].type != FVM_VALUE_OBJECT))))
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    view->retained_revision = 0; /* Ordinary or subsequent publication supersedes the scoped promise. */
    previous = input_revision(c, "sceneRevision");
    shown = input_revision(c, "frameRevision");
    pane_only = count >= 4 && args[1].boolean && shown && args[0].number > shown &&
        previous == view->displayed_scene && (view->camera_revision || view->damage_count ||
            (shown == view->painted_revision && !view->raster_pending));
    if (view->camera_revision && !view->camera_settling && !view->camera_failed && args[0].number)
    {
        const int request = count == 1 || !args[1].boolean ? PAIRED_CAMERA_REPAINT_SCENE : PAIRED_CAMERA_REPAINT_CONTENT;
        /* EN: Retain pane changes without starting another raster at the same camera position.
         * RU: Сохранить изменения окон без новой отрисовки при прежней позиции камеры. */
        if (pane_only && queue_damage(view, c, object, (unsigned long)args[0].number,
            (unsigned)args[2].number, args + 3, count >= 5, NULL))
        {
            fvm_value_boolean(out, 1);
            return FVM_OK;
        }
        if (request > view->camera_repaint)
        {
            view->camera_repaint = request;
        }
        fvm_value_boolean(out, 1);
        return FVM_OK;
    }
#endif
    fvm_value_boolean(out, 1);
    result = input_number(c, object, "frameRevision", args[0].number);
    if (result == FVM_OK && (count == 1 || !args[1].boolean))
    {
        result = input_number(c, object, "sceneRevision", args[0].number);
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    if (result == FVM_OK && pane_only &&
        queue_damage(view, c, object, (unsigned long)args[0].number, (unsigned)args[2].number, args + 3,
            count >= 5, count >= 5 && !view->camera_revision ? edges : NULL))
    {
        queue_ink(view, c, (unsigned)args[2].number, (unsigned long)args[0].number,
            count == 5 ? args[4].object : NULL, count == 6 ? args[5].object : NULL);
        if (view->camera_revision)
        {
            view->camera_revision = (unsigned long)args[0].number;
        }
        return result;
    }
    reset_ink(view);
    discard_damage(view, c, object);
    if (view->camera_revision)
    {
        FVM_Value empty;
        fvm_value_undefined(&empty);
        (void)fvm_object_set(c, object, "cameraIndicator", &empty);
    }
    view->camera_revision = 0;
    view->camera_settling = 0;
    view->camera_failed = 0;
    view->camera_repaint = 0;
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
        view->retained_revision = 0;
        reset_ink(view);
        if (!view->camera_revision)
        {
            view->camera_from = shown;
        }
        view->camera_revision = (unsigned long)args[0].number;
        view->camera_settling = 0;
        view->camera_x = args[1].number;
        view->camera_y = args[2].number;
    }
#else
    (void)state;
#endif
    fvm_value_boolean(out, result == FVM_OK);
    return result;
}


/* EN: Settle the latest camera without changing the scene or entering the renderer from AS.
 * RU: Принять последнюю позицию камеры без замены сцены и входа из AS в растер. */
static FVM_Result finish_camera(FVM_Context *context, FVM_Object *object, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
#ifdef FVM_STYXRPC_ASYNC_RASTER
    FVM_PairedView *view = state;
#endif
    if (count != 1 || !valid_frame_revision(args))
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    if (view->camera_revision)
    {
        FVM_Result result;
        if (args[0].number <= input_revision(context, "frameRevision"))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (view->camera_repaint)
        {
            FVM_Value publication[2];
            const unsigned length = view->camera_repaint == PAIRED_CAMERA_REPAINT_SCENE ? 1U : 2U;
            publication[0] = args[0];
            fvm_value_boolean(publication + 1, 1);
            view->camera_settling = 1;
            return publish_frame(context, object, length, publication, out, state);
        }
        result = input_number(context, object, "frameRevision", args[0].number);
        if (result != FVM_OK)
        {
            return result;
        }
        view->camera_revision = (unsigned long)args[0].number;
        view->camera_settling = 1;
    }
#else
    return publish_frame(context, object, count, args, out, state);
#endif
    fvm_value_boolean(out, 1);
    return FVM_OK;
}

/* Copyright (c) 2026 bhgv
 * EN: Native capture of pointer moves for a marked, displayed pane.
 * RU: Нативный захват движений указателя для показанной панели.
 */


/* EN: Cancel the preview while retaining any data borrowed by an in-flight job.
 * RU: Снять предпросмотр, сохранив данные, заимствованные текущей задачей. */
static void cancel_drag(FVM_PairedView *view, int repaint)
{
    if (view->drag_key)
    {
        ++view->drag_epoch;
        view->drag_key = 0;
        view->drag_released = 0;
        if (repaint)
        {
            view->painted_revision = 0;
        }
    }
}


/* EN: Start one drag against a pane in the tree actually displayed by SDL.
 * RU: Начать перетаскивание панели в дереве, показанном SDL. */
static FVM_Result begin_drag(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *data)
{
    FVM_PairedView *view = data;
    unsigned key;
    int touch = view->last_input_kind == FVM_DESKTOP_EVENT_TOUCH;
    (void)receiver;
    fvm_value_boolean(out, 0);
    if (count != 4 || args[0].type != FVM_VALUE_NUMBER || args[1].type != FVM_VALUE_NUMBER ||
        args[2].type != FVM_VALUE_NUMBER || args[3].type != FVM_VALUE_NUMBER ||
        !(args[0].number >= 1 && args[0].number <= 65535) ||
        !(args[1].number >= 0 && args[1].number < view->surface.width) ||
        !(args[2].number >= 0 && args[2].number < view->surface.height) ||
        !(args[3].number >= 0 && args[3].number <= 128))
    {
        return FVM_OK;
    }
    key = (unsigned)args[0].number;
    if (view->drag_key || view->raster_pending || !view->displayed_recording ||
        view->displayed_scene != input_revision(c, "sceneRevision") ||
        !fvm_movie_raster_can_drag(view->displayed_recording, key, args[1].number, args[2].number, args[3].number, touch))
    {
        return FVM_OK;
    }
    fvm_movie_drag_destroy(view->drag_layers);
    view->drag_layers = NULL;
    view->drag_key = key;
    ++view->drag_epoch;
    view->drag_origin_x = (int)args[1].number;
    view->drag_origin_y = (int)args[2].number;
    view->drag_dx = 0;
    view->drag_dy = 0;
    view->drag_painted_x = 0;
    view->drag_painted_y = 0;
    view->drag_shown = 0;
    view->drag_released = 0;
    view->drag_touch = touch;
    fvm_value_boolean(out, 1);
    return FVM_OK;
}


/* EN: Update only native translation for captured moves. Return zero to consume a move,
 * or the pane key for the one release that must reach ActionScript.
 * RU: Менять только нативный сдвиг при движении. Вернуть ноль для поглощённого
 * движения или ключ панели при единственном отпускании для ActionScript. */
static int drag_transition(FVM_PairedView *view, FVM_DesktopHostEvent *event)
{
    int group, move, up;
    if (!view->drag_key || view->drag_released)
    {
        return -1;
    }
    group = view->drag_touch;
    if ((!group && (event->kind != FVM_DESKTOP_EVENT_MOUSE || event->code != FVM_DESKTOP_BUTTON_LEFT)) ||
        (group && (event->kind != FVM_DESKTOP_EVENT_TOUCH || event->code != 2)))
    {
        cancel_drag(view, 1);
        return -1;
    }
    move = event->phase == (group ? 2 : FVM_MOUSE_EVENT_MOVE);
    up = event->phase == (group ? 3 : FVM_MOUSE_EVENT_UP);
    if (!move && !up)
    {
        cancel_drag(view, 1);
        return -1;
    }
    if (event->x < 0 || event->x >= view->surface.width)
    {
        event->x = event->x < 0 ? 0 : view->surface.width - 1;
    }
    if (event->y < 0 || event->y >= view->surface.height)
    {
        event->y = event->y < 0 ? 0 : view->surface.height - 1;
    }
    view->drag_dx = (int)event->x - view->drag_origin_x;
    view->drag_dy = (int)event->y - view->drag_origin_y;
    if (up)
    {
        view->drag_released = 1;
        return (int)view->drag_key;
    }
    return 0;
}

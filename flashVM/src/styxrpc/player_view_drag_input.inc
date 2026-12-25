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
        ++view->activity;
        view->drag_key = 0;
        fvm_desktop_window_drag_motion(view->window, 0);
        view->drag_released = 0;
        view->drag_drop_revision = 0;
        if (view->drag_event_pending)
        {
            view->drag_event_result = -1;
        }
        if (repaint)
        {
            view->painted_revision = 0;
        }
    }
}


/* EN: Start one drag against a pane in the tree actually displayed by SDL.
 * RU: Начать перетаскивание панели в дереве, показанном SDL. */
static FVM_Result begin_pane_drag(FVM_Context *c, unsigned count,
    const FVM_Value *args, FVM_Value *out, FVM_PairedView *view, int resize)
{
    unsigned key;
    int touch = view->last_input_kind == FVM_DESKTOP_EVENT_TOUCH;
    fvm_value_boolean(out, 0);
    if (count != 6 || args[0].type != FVM_VALUE_NUMBER || args[1].type != FVM_VALUE_NUMBER ||
        args[2].type != FVM_VALUE_NUMBER || args[3].type != FVM_VALUE_NUMBER ||
        args[4].type != FVM_VALUE_NUMBER || args[5].type != FVM_VALUE_NUMBER ||
        !(args[0].number >= 1 && args[0].number <= 65535) ||
        !(args[1].number >= 0 && args[1].number < view->surface.width) ||
        !(args[2].number >= 0 && args[2].number < view->surface.height) ||
        !(args[3].number >= 0 && args[3].number <= 128) ||
        !(args[4].number >= 0 && args[4].number <= view->surface.width) ||
        !(args[5].number >= 0 && args[5].number <= view->surface.height))
    {
        return FVM_OK;
    }
    key = (unsigned)args[0].number;
    if (view->drag_key || view->camera_revision || view->camera_cache_from || !view->displayed_recording ||
        view->displayed_scene != input_revision(c, "sceneRevision") ||
        !fvm_movie_raster_can_drag(view->displayed_recording, key, args[1].number, args[2].number, args[3].number, touch || resize))
    {
        return FVM_OK;
    }
    if (view->input_offered)
    {
        /* Commit the FIFO head only after geometry and capture admission agree. */
        view->drag_event_pending = 0;
        view->input_offered = 0;
    }
    /* The worker may still borrow old planes. Only the current capture can reuse them. */
    view->drag_key = key;
    view->drag_resize = resize;
    ++view->drag_epoch;
    if (view->drag_layers && view->drag_reuse_key == key)
    {
        view->drag_layers_epoch = view->drag_epoch;
    }
    view->drag_reuse_key = 0;
    view->drag_deadline = 0;
    view->drag_origin_x = (int)args[1].number;
    view->drag_origin_y = (int)args[2].number;
    view->drag_dx = 0;
    view->drag_dy = 0;
    view->drag_travel = 0;
    view->drag_painted_x = 0;
    view->drag_painted_y = 0;
    view->drag_shown = 0;
    view->drag_released = 0;
    view->drag_hidden = 0;
    view->drag_painted_hidden = 0;
    view->drag_shelf_width = (int)args[4].number;
    view->drag_shelf_top = (int)args[5].number;
    view->drag_touch = touch;
    if (!touch)
    {
        fvm_desktop_window_drag_motion(view->window, 1);
    }
    fvm_value_boolean(out, 1);
    return FVM_OK;
}


static FVM_Result begin_drag(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *data)
{
    (void)receiver;
    return begin_pane_drag(c, count, args, out, data, 0);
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
    if (abs(view->drag_dx) > view->drag_travel)
    {
        view->drag_travel = abs(view->drag_dx);
    }
    if (abs(view->drag_dy) > view->drag_travel)
    {
        view->drag_travel = abs(view->drag_dy);
    }
    if (up)
    {
        fvm_desktop_window_drag_motion(view->window, 0);
        view->drag_hidden = event->x < view->drag_shelf_width && event->y >= view->drag_shelf_top;
        view->drag_released = 1;
        return (int)view->drag_key;
    }
    return 0;
}


/* EN: Apply captured moves before AS dispatch. Hold the first release or other
 * transition for the regular input consumer, preserving the original FIFO order.
 * RU: Применить захваченные движения до AS. Сохранить отпускание или другое
 * событие для обычного обработчика, сохраняя порядок очереди. */
static void advance_drag_input(FVM_PairedView *view)
{
    if (view->drag_event_pending || view->drag_released)
    {
        return;
    }
    while (fvm_desktop_window_take_input(view->window, 0, &view->drag_event))
    {
        view->drag_event_result = drag_transition(view, &view->drag_event);
        if (view->drag_event_result)
        {
            view->drag_event_pending = 1;
            ++view->activity;
            return;
        }
    }
}


/* EN: Reserve the native event at the head for the script's local gesture pass.
 * Offer a captured release or a pointer event. Unclaimed events stay in order.
 * RU: Сохранить первое нативное событие для локальной обработки жеста в скрипте.
 * Предложить отпускание захвата или событие указателя. Порядок событий сохраняется. */
static int offer_pointer_input(FVM_PairedView *view)
{
    const FVM_DesktopHostEvent *event = &view->drag_event;
    if (!view->drag_event_pending)
    {
        if (!fvm_desktop_window_take_input(view->window, 0, &view->drag_event))
        {
            return 0;
        }
        view->drag_event_result = -1;
        view->drag_event_pending = 1;
    }
    if (view->drag_event_result > 0)
    {
        return 1;
    }
    view->input_offered = event->kind == FVM_DESKTOP_EVENT_MOUSE ||
        event->kind == FVM_DESKTOP_EVENT_TOUCH || event->kind == FVM_DESKTOP_EVENT_WHEEL;
    return view->input_offered;
}

/* Copyright (c) 2026 bhgv
 * EN: Owner-thread poll interface for copied native SDL events.
 * RU: Опрос копий событий SDL в потоке владельца фильма.
 */
#ifdef FVM_STYXRPC_WINDOW

/* EN: Store a copied numeric field on the movie's rooted input object.
 * RU: Сохранить числовое поле в удерживаемом объекте ввода фильма. */
static FVM_Result input_number(FVM_Context *c, FVM_Object *receiver, const char *name, double number)
{
    FVM_Value value;
    fvm_value_number(&value, number);
    return fvm_object_set(c, receiver, name, &value);
}

#include "player_view_resize.inc"
#include "player_view_damage.inc"
#include "player_view_frame.inc"
#ifdef FVM_STYXRPC_ASYNC_RASTER
#include "player_view_drag_input.inc"
#else
/* EN: A renderer without jobs declines native drag capture.
 * RU: Растер без рабочих задач отклоняет нативный захват перетаскивания. */
static FVM_Result begin_drag(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *data)
{
    (void)c;
    (void)receiver;
    (void)count;
    (void)args;
    (void)data;
    fvm_value_boolean(out, 0);
    return FVM_OK;
}
#endif

/* EN: Opt the current movie into polling. The SDL owner applies the change on its next turn.
 * RU: Включить опрос для фильма. Владелец SDL применит его на следующем шаге. */
static FVM_Result enable_input(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)args;
    (void)state;
    fvm_value_boolean(out, 1);
    return count ? FVM_INVALID_ARGUMENT : fvm_object_set(c, receiver, "enabled", out);
}


/* EN: Read the active capture key or one field of the last copied event.
 * RU: Прочитать ключ текущего захвата или поле последнего скопированного события. */
static FVM_Result input_field(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)state;
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    if (fvm_value_string_size(args) == 7 && memcmp(args[0].string, "dragKey", 7) == 0)
    {
        FVM_PairedView *view = state;
        fvm_value_number(out, view->drag_key);
        return FVM_OK;
    }
    if (fvm_value_string_size(args) == 10 && memcmp(args[0].string, "dragTravel", 10) == 0)
    {
        FVM_PairedView *view = state;
        fvm_value_number(out, view->drag_travel);
        return FVM_OK;
    }
#endif
    return fvm_object_get_bytes(c, receiver, args[0].string, fvm_value_string_size(args), out);
}


#include "player_view_clipboard.inc"


/* EN: Copy one event from the head. The resize kind accepts only resize.
 * True admits a captured release or offers a pointer event for local handling.
 * False keeps the latest adjacent move. Fields last until the next take.
 * RU: Скопировать первое событие. Код размера допускает только смену размера.
 * True принимает отпускание захвата или предлагает событие локальному обработчику.
 * False оставляет последнее соседнее движение. Поля доступны до нового вызова. */
static FVM_Result take_input(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_PairedView *view = state;
    FVM_DesktopHostEvent event;
    FVM_Result result;
    const char *names[] = {"code", "phase", "x", "y", "wheel", "control", "timeMs", "dragDrop", "fromTouch"};
    double numbers[sizeof(names) / sizeof(names[0])];
    size_t i;
    int drag = -1;
    int motion_mode = count == 1 && args[0].type == FVM_VALUE_BOOLEAN;
    int gesture_only = motion_mode && args[0].boolean;
    unsigned kind = 0;
    view->reference_gesture = 0;
    view->clipboard_gesture = 0;
    view->wheel_event.kind = 0;
    if (count && !motion_mode)
    {
        if (count != 1 || args[0].type != FVM_VALUE_NUMBER ||
            (args[0].number != FVM_DESKTOP_EVENT_RESIZE && args[0].number != FVM_DESKTOP_EVENT_KEY &&
             args[0].number != FVM_DESKTOP_EVENT_TEXT))
        {
            return FVM_INVALID_ARGUMENT;
        }
        kind = (unsigned)args[0].number;
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    view->input_offered = 0;
    if (!kind && (input_revision(c, "sceneRevision") != view->displayed_scene ||
        (!gesture_only && !view->drag_key && input_revision(c, "frameRevision") != view->painted_revision)))
    {
        fvm_value_number(out, 0);
        return FVM_OK;
    }
    if (!kind && view->drag_key)
    {
        advance_drag_input(view);
    }
    if (gesture_only && !offer_pointer_input(view))
    {
        fvm_value_number(out, 0);
        return FVM_OK;
    }
    if (view->drag_event_pending)
    {
        if (kind && view->drag_event.kind != kind)
        {
            fvm_value_number(out, 0);
            return FVM_OK;
        }
        event = view->drag_event;
        drag = view->drag_event_result;
        view->drag_event_pending = view->input_offered;
    }
    else
#endif
    if (gesture_only || !fvm_desktop_window_take_input(view->window, kind, &event))
    {
        fvm_value_number(out, 0);
        return FVM_OK;
    }
    /* EN: A bounded AS drain needs another turn only while input remains.
     * RU: После ограниченной порции AS нужен повторный проход лишь при наличии ввода. */
    if (!gesture_only && (fvm_desktop_window_has_input(view->window)
#ifdef FVM_STYXRPC_ASYNC_RASTER
        || view->drag_event_pending
#endif
        ))
    {
        ++view->activity;
    }
    if (event.kind == FVM_DESKTOP_EVENT_MOUSE && !gesture_only)
    {
        if (motion_mode && !gesture_only && event.phase == FVM_MOUSE_EVENT_MOVE && event.code &&
            view->mouse_button == event.code)
        {
            fvm_desktop_window_latest_motion(view->window, &event, view->mouse_x, view->mouse_y);
        }
        view->mouse_x = event.x;
        view->mouse_y = event.y;
        view->mouse_button = event.phase == FVM_MOUSE_EVENT_UP ? 0 : event.code;
    }
    else if (event.kind == FVM_DESKTOP_EVENT_FOCUS)
    {
        view->mouse_button = 0;
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    view->last_input_kind = event.kind;
#endif
    numbers[0] = event.code;
    numbers[1] = event.phase;
    numbers[2] = event.x;
    numbers[3] = event.y;
    numbers[4] = event.wheel;
    numbers[5] = event.control;
    numbers[6] = event.time_ms;
    numbers[7] = drag > 0 ? drag : 0;
    numbers[8] = event.from_touch;
    result = FVM_OK;
    for (i = 0; result == FVM_OK && i < sizeof(names) / sizeof(names[0]); ++i)
    {
        result = input_number(c, receiver, names[i], numbers[i]);
    }
    if (result == FVM_OK)
    {
        FVM_Value bytes, text;
        unsigned short units[FVM_DESKTOP_INPUT_UTF8];
        size_t used;
        result = fvm_value_string(&bytes, event.text);
        if (result == FVM_OK)
        {
            result = fvm_value_get_utf16(&bytes, units, sizeof(units) / sizeof(units[0]), &used);
        }
        if (result == FVM_OK)
        {
            result = fvm_value_string_utf16(c, units, used, &text);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_set(c, receiver, "text", &text);
        }
    }
    if (result == FVM_OK)
    {
        fvm_value_number(out, event.kind);
        if (event.kind == FVM_DESKTOP_EVENT_WHEEL)
        {
            view->wheel_event = event;
        }
        view->reference_gesture = (event.kind == FVM_DESKTOP_EVENT_MOUSE && event.phase == FVM_MOUSE_EVENT_DOWN &&
            event.code == FVM_DESKTOP_BUTTON_LEFT) ||
            (event.kind == FVM_DESKTOP_EVENT_TOUCH && event.phase == 1 && event.code == 2);
        if (view->reference_gesture)
        {
            view->clipboard_gesture = CLIPBOARD_READ | CLIPBOARD_WRITE;
        }
        else if (event.kind == FVM_DESKTOP_EVENT_KEY && event.phase && event.control)
        {
            if (event.code == 'V')
            {
                view->clipboard_gesture = CLIPBOARD_READ;
            }
            else if (event.code == 'C' || event.code == 'X')
            {
                view->clipboard_gesture = CLIPBOARD_WRITE;
            }
        }
    }
    return result;
}


/* EN: Merge the current camera or shelf wheel with its compatible queued successors.
 * RU: Объединить текущее событие колеса стола или полки с совместимыми соседями. */
static FVM_Result coalesce_wheel(FVM_Context *context, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *owner)
{
    FVM_PairedView *view = owner;
    double delta = 0;
    (void)context;
    (void)receiver;
    (void)args;
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (view->wheel_event.kind == FVM_DESKTOP_EVENT_WHEEL && view->window)
    {
        delta = fvm_desktop_window_coalesce_wheel(view->window, &view->wheel_event);
        view->wheel_event.kind = 0;
    }
    fvm_value_number(out, delta);
    return FVM_OK;
}


/* EN: Forward one counted string from the last primary press. Deny repeat requests.
 * RU: Передать строку заданной длины по последнему основному нажатию. Запретить повторный вызов. */
static FVM_Result reference_action(FVM_Context *c, unsigned count, const FVM_Value *args, FVM_Value *out,
    FVM_PairedView *view, int open)
{
    int ok = 0;
    (void)c;
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (view->reference_gesture)
    {
        view->reference_gesture = 0;
        view->clipboard_gesture = 0;
        if (open)
        {
            ok = fvm_desktop_window_open_reference(view->window, args[0].string, fvm_value_string_size(args));
        }
        else
        {
            ok = fvm_desktop_window_copy_text(view->window, args[0].string, fvm_value_string_size(args));
        }
    }
    fvm_value_boolean(out, ok);
    return FVM_OK;
}


/* EN: Copy the text selected by a native input gesture; return whether SDL accepted it.
 * RU: Скопировать текст по жесту ввода и вернуть, принял ли его SDL. */
static FVM_Result copy_reference_text(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)receiver;
    return reference_action(c, count, args, out, (FVM_PairedView *)state, 0);
}


/* EN: Open the documentation URL selected by a native input gesture.
 * RU: Открыть URL документации, выбранный жестом ввода. */
static FVM_Result open_reference_url(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)receiver;
    return reference_action(c, count, args, out, (FVM_PairedView *)state, 1);
}

#ifdef FVM_STYXRPC_ASYNC_RASTER
/* EN: Claim the offered pointer without waiting for a raster or terminal credit.
 * RU: Снять предложенное событие указателя, не ожидая растра или ответа терминала. */
static FVM_Result accept_input(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_PairedView *view = state;
    int accepted = 0;
    (void)c;
    (void)receiver;
    (void)args;
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    view->reference_gesture = 0;
    view->clipboard_gesture = 0;
    if (view->input_offered && view->drag_event_pending)
    {
        view->input_offered = 0;
        view->drag_event_pending = 0;
        ++view->activity;
        accepted = 1;
    }
    fvm_value_boolean(out, accepted);
    return FVM_OK;
}
#endif


/* EN: Apply the opt-in for the committed scene. Clear old FIFO entries across movie replacement.
 * RU: Применить режим активного фильма. При замене сбросить очередь предыдущего фильма. */
static int update_input_owner(FVM_PairedView *view, FVM_Context *c)
{
    FVM_Value object, serial, enabled;
    int direct = 0;
    unsigned long owner = 0;
    if (fvm_get_global(c, "hostInput", &object) == FVM_OK && object.type == FVM_VALUE_OBJECT &&
        fvm_object_get(c, object.object, "serial", &serial) == FVM_OK && serial.type == FVM_VALUE_NUMBER &&
        serial.number >= 1 && serial.number <= (double)view->input_serial)
    {
        owner = (unsigned long)serial.number;
        direct = fvm_object_get(c, object.object, "enabled", &enabled) == FVM_OK &&
            enabled.type == FVM_VALUE_BOOLEAN && enabled.boolean;
    }
    if (owner != view->input_owner)
    {
        if (!fvm_desktop_window_follow_size(view->window, 0, 0, 0, 0))
        {
            return -1;
        }
        fvm_desktop_window_host_input(view->window, 0);
        view->input_owner = owner;
        view->painted = 0;
        view->painted_revision = 0;
        view->mouse_button = 0;
        view->reference_gesture = 0;
        view->clipboard_gesture = 0;
        memset(view->clipboard_writes, 0, sizeof(view->clipboard_writes));
#ifdef FVM_STYXRPC_ASYNC_RASTER
        view->displayed_scene = 0;
        view->damage_count = 0;
        view->camera_revision = 0;
        view->camera_settling = 0;
        view->camera_failed = 0;
        view->drag_event_pending = 0;
        cancel_drag(view, 0);
#endif
    }
    fvm_desktop_window_host_input(view->window, direct);
    return direct;
}
#endif


/* [GC:] EN/RU: See player_view.h. / См. player_view.h. */
FVM_Result fvm_paired_view_install_input(FVM_PairedView *view, FVM_Context *context, struct StyxClient *session)
{
#ifdef FVM_STYXRPC_WINDOW
    if (view && view->windowed)
    {
        FVM_GCRootScope *roots;
        FVM_Value object;
        FVM_Result result = fvm_gc_roots_begin(context, &roots);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_value_undefined(&object);
        result = fvm_object_create(context, &object.object);
        if (result == FVM_OK)
        {
            object.type = FVM_VALUE_OBJECT;
            result = fvm_gc_roots_add(roots, &object);
        }
        if (result == FVM_OK)
        {
            result = input_number(context, object.object, "serial", (double)++view->input_serial);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "enable", enable_input, view, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "take", take_input, view, NULL);
        }
#ifdef FVM_STYXRPC_ASYNC_RASTER
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "accept", accept_input, view, NULL);
        }
#endif
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "coalesceWheel", coalesce_wheel, view, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "get", input_field, view, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "enableResize", enable_resize, NULL, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "commitViewport", commit_viewport,
                NULL, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "publishFrame", publish_frame, view, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "publishCamera", publish_camera, view, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "finishCamera", finish_camera, view, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "drag", begin_drag, view, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "copyText", copy_reference_text, view, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, object.object, "openHelpURL", open_reference_url, view, NULL);
        }
        if (result == FVM_OK)
        {
            result = install_clipboard(context, object.object, view);
        }
        if (result == FVM_OK)
        {
            result = fvm_player_asset_text_install(context, object.object, session);
        }
        if (result == FVM_OK)
        {
            result = fvm_player_native_source_install(context, object.object);
        }
        if (result == FVM_OK)
        {
            result = fvm_player_crash_reports_install(context, object.object);
        }
        if (result == FVM_OK)
        {
            result = fvm_help_history_install(context, object.object, &view->help_history);
        }
#ifdef FVM_STYXRPC_RASTER
        if (result == FVM_OK)
        {
            result = fvm_paired_preview_install(context, object.object);
        }
        if (result == FVM_OK)
        {
            result = fvm_paired_catalog_install(context, object.object);
        }
#endif
        if (result == FVM_OK)
        {
            result = fvm_set_global(context, "hostInput", &object);
        }
        fvm_gc_roots_end(roots);
        return result;
    }
#else
    (void)view;
    (void)context;
    (void)session;
#endif
    return FVM_OK;
}

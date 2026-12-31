/* Copyright (c) 2026 bhgv
 * EN: Fence native input and stroke previews by the current movie owner.
 * RU: Привязывать нативный ввод и предпросмотр мазка к владельцу фильма.
 */


/* EN: Apply the opt-in for the committed scene. Clear old FIFO entries across movie replacement.
 * RU: Применить режим активного фильма. При замене сбросить очередь предыдущего фильма. */
static int update_input_owner(FVM_PairedView *view, FVM_Context *c)
{
    FVM_Value object, serial, enabled, callback;
    int direct = 0, shortcuts, closes;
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
        fvm_desktop_window_stage_wheel_axes(view->window, 0);
        view->input_owner = owner;
        view->painted = 0;
        view->painted_revision = 0;
        view->mouse_button = 0;
        view->reference_gesture = 0;
        view->clipboard_gesture = 0;
        memset(view->clipboard_writes, 0, sizeof(view->clipboard_writes));
#ifdef FVM_STYXRPC_ASYNC_RASTER
        view->displayed_scene = 0;
        view->retained_revision = 0;
        view->stage_bound = view->stage_motion = view->stage_rebound = 0;
        view->stage_movie_preview = 0;
        view->stage_revision = 0;
        view->tab_presented = view->editor_recover_scene = 0;
        view->damage_count = 0;
        reset_ink(view);
        view->camera_revision = 0;
        view->camera_settling = 0;
        view->camera_failed = 0;
        view->camera_repaint = 0;
        view->drag_event_pending = 0;
        cancel_drag(view, 0);
#endif
    }
    direct = direct && !view->remote_input;
    fvm_desktop_window_host_input(view->window, direct);
    shortcuts = fvm_get_global(c, "styxTerminal", &object) == FVM_OK && object.type == FVM_VALUE_OBJECT &&
        fvm_object_get(c, object.object, "onTerminalEvent", &callback) == FVM_OK &&
        fvm_styxrpc_player_avm2_callback(c, &callback);
    closes = shortcuts && fvm_object_get(c, object.object, "windowCloseInStage", &enabled) == FVM_OK &&
        enabled.type == FVM_VALUE_BOOLEAN && enabled.boolean;
    fvm_desktop_window_stage_shortcuts(view->window, shortcuts && !view->remote_input, closes && !view->remote_input);
    return direct;
}


/* EN: Gate the native producer and direct input before a guest handover.
 * Discard host drag/clipboard permissions and borrowed pending FIFO offers.
 * RU: Перекрыть нативный провайдер и прямой ввод перед переключением.
 * Отозвать drag, разрешения clipboard и отложенные предложения FIFO. */
static void input_route_window(FVM_PairedView *view, int remote, int suspended)
{
    remote = remote || suspended;
    if (view->remote_input == remote && view->input_suspended == suspended)
    {
        return;
    }
    view->remote_input = remote;
    view->input_suspended = suspended;
    view->mouse_button = 0;
    view->reference_gesture = 0;
    view->clipboard_gesture = 0;
    memset(view->clipboard_writes, 0, sizeof(view->clipboard_writes));
    if (view->window)
    {
#ifdef FVM_STYXRPC_ASYNC_RASTER
        cancel_drag(view, 1);
        view->drag_event_pending = 0;
        view->input_offered = 0;
#endif
        if (!remote || suspended)
        {
            fvm_desktop_window_dvi1(view->window, NULL, 0, 0);
        }
        fvm_desktop_window_block_guest_input(view->window, remote);
        fvm_desktop_window_host_input(view->window, 0);
    }
    else if (view->terminal_input && (!remote || suspended))
    {
        dvm_sdl_input_bind(view->terminal_input, 0, 0, 0, 0);
    }
    view->painted = 0;
}

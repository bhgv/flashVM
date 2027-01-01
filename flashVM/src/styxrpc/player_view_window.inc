/* Copyright (c) 2026 bhgv
 * EN: Window lifetime, stage geometry and delegated terminal input on the VM owner.
 * RU: Жизненный цикл окна, геометрия сцены и делегированный ввод в потоке VM.
 */


/* EN: Use the native input already admitted on the SDL owner and match the canvas.
 * RU: Применить принятый у SDL-владельца ввод и согласовать размеры холста. */
static int update_window(FVM_PairedView *view, FVM_Context *context, FVM_Object *root, FVM_Affine *viewport)
{
    unsigned int previous_width = view->surface.width;
    unsigned int previous_height = view->surface.height;
    unsigned int bounds[4] = {0, 0, 0, 0};
    unsigned long input;
    FVM_Value input_object, desktop;
    const char *title;
    int follow, direct;
#ifdef FVM_STYXRPC_ASYNC_RASTER
    const int measure = view->trace_frames && view->seen_input != fvm_desktop_window_input_serial(view->window);
    OwnerStamp begin, geometry, window, stage, events;
    if (measure)
    {
        begin = owner_stamp(view);
    }
#endif
    title = fvm_get_global(context, "hostInput", &input_object) == FVM_OK &&
        input_object.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, input_object.object, "desktopIdeWindow", &desktop) == FVM_OK &&
        desktop.type == FVM_VALUE_BOOLEAN && desktop.boolean ? "Dis IDE" : "FlashVM Styx";
    follow = resize_policy(context, bounds) != NULL;
    if (!stage_surface(view, context, viewport))
    {
        return -1;
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    if (measure)
    {
        geometry = owner_stamp(view);
    }
#endif
    if (previous_width != view->surface.width || previous_height != view->surface.height)
    {
#ifdef FVM_STYXRPC_ASYNC_RASTER
        reset_ink(view);
#endif
        view->painted_revision = 0;
        view->painted = 0;
        if (view->window && !follow)
        {
            stop_wake(&view->wake);
            fvm_desktop_window_close(view->window);
            view->window = NULL;
        }
    }
    if (!view->window)
    {
        ViewWake *wake = &view->wake;
        int policy = FVM_STAGE3D_CPU;
#ifdef FVM_STYXRPC_ASYNC_RASTER
        if (!view->capture)
        {
            (void)fvm_stage3d_get_renderer(context, &policy);
        }
#endif
        view->window = fvm_desktop_window_open_models(title, view->surface.width, view->surface.height, policy);
        if (!view->window)
        {
            return -1;
        }
        fvm_desktop_window_block_guest_input(view->window, view->remote_input);
        wake->event = SDL_RegisterEvents(1);
        if (!wake->mux || wake->event == (Uint32)-1 || pthread_create(&wake->thread, NULL, forward_wake, wake))
        {
            return -1;
        }
        wake->running = 1;
    }
    fvm_model_texture_route(context, fvm_desktop_window_model_path(view->window));
    fvm_desktop_window_set_title(view->window, title);
    direct = update_input_owner(view, context);
    if (direct < 0 || !fvm_desktop_window_follow_size(view->window, follow ? bounds[0] : 0, follow ? bounds[1] : 0,
            follow ? bounds[2] : 0, follow ? bounds[3] : 0) ||
        (follow && !fvm_desktop_window_canvas(view->window, view->surface.width, view->surface.height)))
    {
        fprintf(stderr, "flashvm_styx_player: window extent update: %s\n", fvm_desktop_window_error());
        return -1;
    }
    input = fvm_desktop_window_input_serial(view->window);
    if (view->seen_input != input
#ifdef FVM_STYXRPC_ASYNC_RASTER
        && !view->drag_key
#endif
    )
    {
        ++view->activity;
    }
    view->seen_input = input;
#ifdef FVM_STYXRPC_ASYNC_RASTER
    if (measure)
    {
        window = owner_stamp(view);
    }
#endif
    if (fvm_desktop_window_status(view->window) != FVM_OK ||
        fvm_desktop_window_sync_stage(view->window, context) != FVM_OK)
    {
        return -1;
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    if (measure)
    {
        stage = owner_stamp(view);
    }
#endif
    if (!view->remote_input && !direct &&
        fvm_desktop_window_pump_clip_input(view->window, context, root, -viewport->x0, -viewport->y0) != FVM_OK)
    {
        return -1;
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    if (measure)
    {
        events = owner_stamp(view);
    }
#endif
    if (view->terminal_input && view->remote_input && !view->input_suspended)
    {
        int editable = 0;
        fvm_desktop_window_dvi1(view->window, view->terminal_input, -viewport->x0, -viewport->y0);
        if (fvm_input_accepts_text(context, &editable) != FVM_OK)
        {
            return -1;
        }
        fvm_desktop_window_dvi1_text(view->window, editable);
    }
#ifdef FVM_STYXRPC_ASYNC_RASTER
    if (measure)
    {
        owner_window_time(begin, geometry, window, stage, events, owner_stamp(view));
    }
#endif
    return 1;
}

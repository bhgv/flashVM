/* Copyright (c) 2026 bhgv
 * EN: Map classic Stage layout to SDL rendering and publish native window dimensions.
 * RU: Применять размещение Stage в SDL и передавать размеры окна в виртуальную машину.
 */


/* EN: Draw the fixed raster using the cached logical layout converted to output pixels.
 * RU: Нарисовать растр по сохранённому размещению, переведённому в пиксели вывода. */
static int draw_classic_stage(FVM_DesktopWindow *view)
{
    int output_width, output_height;
    FVM_Affine transform;
    SDL_FRect destination;
    if (SDL_GetRendererOutputSize(view->renderer, &output_width, &output_height) != 0)
    {
        return -1;
    }
    if (output_width <= 0 || output_height <= 0)
    {
        /* EN: A minimized window has no drawable area.
         * RU: У свёрнутого окна нет области вывода. */
        return 0;
    }
    if (view->stage_raster_viewport)
    {
        destination.x = 0;
        destination.y = 0;
        destination.w = (float)((double)view->logical_width * output_width / view->stage_window_width);
        destination.h = (float)((double)view->logical_height * output_height / view->stage_window_height);
        return SDL_RenderCopyF(view->renderer, view->texture, NULL, &destination);
    }
    if (fvm_host_stage_transform(&view->stage_layout, 0, 0,
            view->stage_window_width, view->stage_window_height, output_width, output_height, &transform) != FVM_OK)
    {
        return -1;
    }
    destination.x = (float)transform.x0;
    destination.y = (float)transform.y0;
    destination.w = (float)((view->stage_fullscreen.cropped ? view->stage_fullscreen.width : view->logical_width) *
                            transform.xx);
    destination.h = (float)((view->stage_fullscreen.cropped ? view->stage_fullscreen.height : view->logical_height) *
                            transform.yy);
    return SDL_RenderCopyF(view->renderer, view->texture, NULL, &destination);
}


/* EN: Redraw the uploaded texture without visiting ActionScript.
 * RU: Повторно показать загруженную текстуру без выполнения ActionScript. */
static void repaint_texture(FVM_DesktopWindow *view);


/* EN/RU: See window.h. / См. window.h. */
FVM_Result fvm_desktop_window_sync_stage(FVM_DesktopWindow *view, FVM_Context *context)
{
    FVM_StageLayout next;
    FVM_StageFullscreenView fullscreen;
    FVM_Result result;
    int width, height, output_width, output_height, changed, mode_changed;
    if (!view || !context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!view->window)
    {
        return fvm_stage_set_viewport(context, view->logical_width, view->logical_height);
    }
    result = fvm_stage_set_fullscreen_host(context, view->direct_input ? NULL : window_fullscreen,
                                          view->direct_input ? NULL : view);
    if (result == FVM_OK)
    {
        result = fvm_stage_sync_fullscreen(context, &fullscreen);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    mode_changed = fullscreen_changed(&view->stage_fullscreen, &fullscreen);
    if (fullscreen.active != view->stage_fullscreen.active)
    {
        memset(&view->input.keyboard, 0, sizeof(view->input.keyboard));
        view->input.keyboard.struct_size = sizeof(view->input.keyboard);
        view->input.left = view->input.right = view->input.up = view->input.down = view->input.space = 0;
        view->input.key_code = view->input.key_down = 0;
        result = view->guest_input_blocked ? FVM_OK : fvm_input_reset_keyboard(context);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    SDL_GetWindowSize(view->window, &width, &height);
    if (width <= 0 || height <= 0)
    {
        return FVM_OK;
    }
    /* EN: Estimate density on the longer axis to reduce pixel rounding error.
     * SDL desktop has no browser zoom. Keep viewport and input in window units.
     * RU: Считать плотность по длинной стороне для уменьшения ошибки округления.
     * В настольном SDL нет масштаба браузера. Ввод остаётся в единицах окна. */
    if (view->renderer && SDL_GetRendererOutputSize(view->renderer, &output_width, &output_height) == 0 &&
        output_width > 0 && output_height > 0)
    {
        const double density = width >= height ? (double)output_width / width : (double)output_height / height;
        result = fvm_stage_set_display_scale(context, density, 1.0);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    result = fullscreen.cropped ? FVM_OK : fvm_stage_set_viewport(context, (unsigned int)width, (unsigned int)height);
    if (result != FVM_OK)
    {
        return result;
    }
#if defined(_WIN32) && defined(SDL_VIDEO_DRIVER_WINDOWS)
    result = sync_stage_caption(view, context);
    if (result != FVM_OK)
    {
        return result;
    }
#endif
    if (view->direct_input || view->min_width)
    {
        if (view->classic_stage && !view->min_width &&
            SDL_RenderSetLogicalSize(view->renderer, (int)view->logical_width, (int)view->logical_height) != 0)
        {
            return FVM_ERROR;
        }
        view->classic_stage = 0;
        view->stage_fullscreen = fullscreen;
        return FVM_OK;
    }
    if (!view->classic_stage)
    {
        view->stage_frame_width = view->logical_width;
        view->stage_frame_height = view->logical_height;
    }
    result = fvm_stage_get_layout(context, view->stage_frame_width, view->stage_frame_height,
        (unsigned int)width, (unsigned int)height, &next);
    if (result != FVM_OK)
    {
        return result;
    }
    if (fullscreen.cropped)
    {
        fullscreen_crop_layout(&next, &fullscreen, width, height);
    }
    changed = !view->classic_stage || width != view->stage_window_width || height != view->stage_window_height ||
        mode_changed ||
        next.x != view->stage_layout.x || next.y != view->stage_layout.y ||
        next.scale_x != view->stage_layout.scale_x || next.scale_y != view->stage_layout.scale_y ||
        next.scale_mode != view->stage_layout.scale_mode;
    if (!view->classic_stage)
    {
        int x, y;
        if (SDL_RenderSetLogicalSize(view->renderer, 0, 0) != 0)
        {
            return FVM_ERROR;
        }
        SDL_GetMouseState(&x, &y);
        view->input.x = x;
        view->input.y = y;
    }
    view->stage_layout = next;
    view->stage_fullscreen = fullscreen;
    view->stage_window_width = width;
    view->stage_window_height = height;
    view->classic_stage = 1;
    if (changed)
    {
        if (mode_changed || next.scale_mode == FVM_STAGE_NO_SCALE || view->stage_raster_viewport)
        {
            result = fvm_stage_request_update(context);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (!mode_changed)
        {
            repaint_texture(view);
        }
    }
    return view->event_error;
}


/* EN/RU: See window.h. / См. window.h. */
void fvm_desktop_window_set_title(FVM_DesktopWindow *view, const char *title)
{
    if (view && view->window && title && strcmp(SDL_GetWindowTitle(view->window), title))
    {
        SDL_SetWindowTitle(view->window, title);
    }
}


/* EN/RU: See window.h. / См. window.h. */
void fvm_desktop_window_stage_shortcuts(FVM_DesktopWindow *view, int enabled, int handles_close)
{
    view->stage_shortcuts = enabled;
    view->stage_close = enabled && handles_close;
}

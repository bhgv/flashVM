/* Copyright (c) 2026 bhgv
 * EN: Map classic Stage layout to SDL rendering and publish native window dimensions.
 * RU: Применять размещение Stage в SDL и передавать размеры окна в виртуальную машину.
 */


/* EN: Draw the fixed raster using the cached logical layout converted to output pixels.
 * RU: Нарисовать растр по сохранённому размещению, переведённому в пиксели вывода. */
static int draw_classic_stage(FVM_DesktopWindow *view)
{
    int output_width, output_height;
    double device_x, device_y;
    SDL_FRect destination;
    if (SDL_GetRendererOutputSize(view->renderer, &output_width, &output_height) != 0)
    {
        return -1;
    }
    device_x = (double)output_width / view->stage_window_width;
    device_y = (double)output_height / view->stage_window_height;
    if (view->stage_raster_viewport)
    {
        destination.x = 0;
        destination.y = 0;
        destination.w = (float)(view->logical_width * device_x);
        destination.h = (float)(view->logical_height * device_y);
        return SDL_RenderCopyF(view->renderer, view->texture, NULL, &destination);
    }
    destination.x = (float)(view->stage_layout.x * device_x);
    destination.y = (float)(view->stage_layout.y * device_y);
    destination.w = (float)(view->logical_width * view->stage_layout.scale_x * device_x);
    destination.h = (float)(view->logical_height * view->stage_layout.scale_y * device_y);
    return SDL_RenderCopyF(view->renderer, view->texture, NULL, &destination);
}


/* EN: Redraw the uploaded texture without visiting ActionScript.
 * RU: Повторно показать загруженную текстуру без выполнения ActionScript. */
static void repaint_texture(FVM_DesktopWindow *view);


/* EN/RU: See window.h. / См. window.h. */
FVM_Result fvm_desktop_window_sync_stage(FVM_DesktopWindow *view, FVM_Context *context)
{
    FVM_StageLayout next;
    FVM_Result result;
    int width, height, changed;
    if (!view || !context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!view->window)
    {
        return fvm_stage_set_viewport(context, view->logical_width, view->logical_height);
    }
    SDL_GetWindowSize(view->window, &width, &height);
    if (width <= 0 || height <= 0)
    {
        return FVM_OK;
    }
    result = fvm_stage_set_viewport(context, (unsigned int)width, (unsigned int)height);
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
    if (view->direct_input)
    {
        if (view->classic_stage && !view->min_width &&
            SDL_RenderSetLogicalSize(view->renderer, (int)view->logical_width, (int)view->logical_height) != 0)
        {
            return FVM_ERROR;
        }
        view->classic_stage = 0;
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
    changed = !view->classic_stage || width != view->stage_window_width || height != view->stage_window_height ||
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
    view->stage_window_width = width;
    view->stage_window_height = height;
    view->classic_stage = 1;
    if (changed)
    {
        if (next.scale_mode == FVM_STAGE_NO_SCALE || view->stage_raster_viewport)
        {
            result = fvm_stage_request_update(context);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        repaint_texture(view);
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

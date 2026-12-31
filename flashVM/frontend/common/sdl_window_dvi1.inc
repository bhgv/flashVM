/* Copyright (c) 2026 bhgv
 * EN: Feed post-SDL-filter window events through the DisVM producer.
 * RU: Передать события окна после фильтра SDL провайдеру DisVM.
 */


/* EN/RU: Contract in window_dvi1.h. / Контракт в window_dvi1.h. */
void fvm_desktop_window_dvi1(FVM_DesktopWindow *view, DvmSdlInput *source,
    double origin_x, double origin_y)
{
    if (!view || !view->window)
    {
        return;
    }
    if (view->dvi1_source && view->dvi1_source != source)
    {
        dvm_sdl_input_bind(view->dvi1_source, 0, 0, 0, 0);
    }
    view->dvi1_source = source;
    view->dvi1_origin_x = origin_x;
    view->dvi1_origin_y = origin_y;
    if (source)
    {
        fvm_desktop_window_block_guest_input(view, 1);
        dvm_sdl_input_bind(source, SDL_GetWindowID(view->window),
            view->logical_width, view->logical_height,
            !view->background && !!(SDL_GetWindowFlags(view->window) & SDL_WINDOW_INPUT_FOCUS));
    }
    else
    {
        window_text_input(view, 0);
    }
}


/* EN/RU: Contract in window_dvi1.h. / Контракт в window_dvi1.h. */
void fvm_desktop_window_dvi1_text(FVM_DesktopWindow *view, int enabled)
{
    if (view)
    {
        window_text_input(view, view->dvi1_source && enabled &&
            !view->background && !view->text_unfocused &&
            dvm_sdl_input_admitted(view->dvi1_source));
    }
}


/* EN: Map event coordinates to authored stage using the displayed layout,
 * including fractional scale and authored origin. SDL logical mode already
 * scales the event; classic Stage uses raw window units. No VM calls.
 * RU: Отобразить координаты события в авторскую сцену по показанному
 * layout, с дробным масштабом и началом. В logical SDL уже преобразовал
 * событие, classic Stage использует единицы окна. Без вызовов VM. */
static void feed_dvi1(FVM_DesktopWindow *view, const SDL_Event *event)
{
    DvmSdlInputTransform map;
    int width = (int)view->logical_width;
    int height = (int)view->logical_height;
    if (!view->dvi1_source)
    {
        return;
    }
    if (view->classic_stage || view->min_width)
    {
        SDL_GetWindowSize(view->window, &width, &height);
    }
    map.touch_width = width;
    map.touch_height = height;
    map.scale_x = 1;
    map.scale_y = 1;
    map.offset_x = view->dvi1_origin_x;
    map.offset_y = view->dvi1_origin_y;
    if (view->classic_stage && width > 0 && height > 0)
    {
        map.scale_x = (double)view->stage_window_width / width / view->stage_layout.scale_x;
        map.scale_y = (double)view->stage_window_height / height / view->stage_layout.scale_y;
        map.offset_x -= view->stage_layout.x / view->stage_layout.scale_x;
        map.offset_y -= view->stage_layout.y / view->stage_layout.scale_y;
        if (view->stage_fullscreen.cropped)
        {
            map.offset_x += view->stage_fullscreen.x;
            map.offset_y += view->stage_fullscreen.y;
        }
    }
    dvm_sdl_input_feed_transformed(view->dvi1_source, event, &map);
}

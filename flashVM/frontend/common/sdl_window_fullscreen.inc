/* Copyright (c) 2026 bhgv
 * EN: Bind SDL desktop fullscreen, monitor dimensions and source-rectangle projection.
 * RU: Подключить полноэкранный режим SDL, размеры монитора и проекцию исходной области.
 */


/* EN: Return a native window status without entering the VM.
 * RU: Вернуть состояние нативного окна без входа в ВМ. */
static FVM_Result window_fullscreen(unsigned int operation, FVM_StageFullscreenDisplay *display, void *userdata)
{
    FVM_DesktopWindow *view = (FVM_DesktopWindow *)userdata;
    const int monitor = SDL_GetWindowDisplayIndex(view->window);
    SDL_DisplayMode desktop;
    if (monitor < 0 || SDL_GetDesktopDisplayMode(monitor, &desktop) != 0 || desktop.w <= 0 || desktop.h <= 0)
    {
        return FVM_UNSUPPORTED;
    }
    if (operation != FVM_STAGE_FULLSCREEN_QUERY &&
        SDL_SetWindowFullscreen(view->window, operation == FVM_STAGE_FULLSCREEN_ENTER ?
                               SDL_WINDOW_FULLSCREEN_DESKTOP : 0) != 0)
    {
        return FVM_NOT_FOUND;
    }
    display->width = (unsigned int)desktop.w;
    display->height = (unsigned int)desktop.h;
    display->active = (SDL_GetWindowFlags(view->window) & SDL_WINDOW_FULLSCREEN) != 0;
    view->stage_fullscreen_native = display->active;
    return FVM_OK;
}


/* EN: Compare the confirmed mode and crop with the last viewport used by rendering and input.
 * RU: Сравнить режим и область с последними параметрами отрисовки и ввода. */
static int fullscreen_changed(const FVM_StageFullscreenView *previous, const FVM_StageFullscreenView *next)
{
    return previous->active != next->active || previous->cropped != next->cropped ||
        previous->x != next->x || previous->y != next->y ||
        previous->width != next->width || previous->height != next->height;
}


/* EN: Center the source rectangle at a uniform scale on the selected monitor.
 * RU: Разместить исходную область по центру монитора с единым масштабом. */
static void fullscreen_crop_layout(FVM_StageLayout *layout, const FVM_StageFullscreenView *crop, int width, int height)
{
    const double horizontal = width / crop->width;
    const double vertical = height / crop->height;
    layout->scale_x = layout->scale_y = horizontal < vertical ? horizontal : vertical;
    layout->x = (width - crop->width * layout->scale_x) * 0.5;
    layout->y = (height - crop->height * layout->scale_y) * 0.5;
}


/* EN: Cap the intermediate texture while retaining aspect and source coordinates at presentation.
 * RU: Ограничить промежуточную текстуру, сохранив пропорции и координаты при показе. */
static unsigned int fullscreen_raster_extent(double pixels)
{
    return pixels >= FVM_DESKTOP_MAX_PIXELS ? FVM_DESKTOP_MAX_PIXELS : (unsigned int)ceil(pixels);
}


/* EN: Permit navigation keys in the noninteractive fullscreen mode.
 * RU: Разрешить клавиши навигации в обычном полноэкранном режиме. */
static int fullscreen_navigation_key(unsigned int code)
{
    return (code >= FVM_KEY_LEFT && code <= FVM_KEY_DOWN) ||
        code == FVM_KEY_SPACE || code == FVM_KEY_SHIFT || code == FVM_KEY_TAB;
}

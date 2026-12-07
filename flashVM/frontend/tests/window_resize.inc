/* Copyright (c) 2026 bhgv
 * EN: Check ordered resize admission in the real window's copied event queue.
 * RU: Проверить порядок событий изменения размера в очереди настоящего окна.
 */


/* EN: Set up a key and adjacent sizes on view. The resize filter must leave
 * the key untouched and preserve the newest extent after the key is taken.
 * RU: Поставить клавишу и соседние размеры в view. Фильтр сохраняет клавишу,
 * после её снятия возвращает последний из размеров. */
static int check_filtered_resize(FVM_DesktopWindow *view)
{
    FVM_DesktopHostEvent event;
    FVM_DesktopEvent *key;
    int passed;
    fvm_desktop_window_host_input(view, 1);
    if (!fvm_desktop_window_follow_size(view, 1, 1, 960, 640))
    {
        return 0;
    }
    key = queue_input(view, FVM_DESKTOP_EVENT_KEY, FVM_MOUSE_EVENT_MOVE, 1, 0);
    if (!key)
    {
        return 0;
    }
    key->code = 39;
    queue_resize(view, 860, 620);
    queue_resize(view, 820, 600);
    event.kind = 0;
    passed = !fvm_desktop_window_take_input(view, FVM_DESKTOP_EVENT_RESIZE, &event) && !event.kind &&
        fvm_desktop_window_take_input(view, 0, &event) &&
        event.kind == FVM_DESKTOP_EVENT_KEY && event.code == 39 &&
        fvm_desktop_window_take_input(view, FVM_DESKTOP_EVENT_RESIZE, &event) &&
        event.kind == FVM_DESKTOP_EVENT_RESIZE && event.x == 820 && event.y == 600 &&
        !fvm_desktop_window_take_input(view, 0, &event);
    fvm_desktop_window_host_input(view, 0);
    if (!fvm_desktop_window_follow_size(view, 0, 0, 0, 0) || !passed)
    {
        fputs("resize filter changed event ordering or lost the newest extent\n", stderr);
        return 0;
    }
    return 1;
}


/* EN: Check actual SDL pixel placement, pointer mapping and the published Stage width.
 * RU: Проверить размещение пикселей SDL, координаты указателя и ширину Stage. */
static int check_classic_stage(FVM_DesktopWindow *view)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_Context *context = NULL;
    FVM_Value stage, mode, width;
    FVM_DesktopInput input;
    FVM_RasterSurface raster = {0};
    FVM_Affine viewport = {1, 0, 0, 1, 0, 0};
    unsigned char left[4], red[4];
    SDL_Rect margin = {0, 0, 1, 1};
    SDL_Rect content = {1, 0, 1, 1};
    int passed = 0;
    SDL_SetWindowSize(view->window, 6, 4);
    if (fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        fvm_desktop_window_sync_stage(view, context) == FVM_OK)
    {
        view->input.x = 3;
        view->input.y = 2;
        fvm_desktop_window_input(view, &input);
        passed = input.x == 1 && input.y == 1 &&
            SDL_SetRenderDrawColor(view->renderer, 0, 0, 0, 255) == 0 &&
            SDL_RenderClear(view->renderer) == 0 && draw_classic_stage(view) == 0 &&
            SDL_RenderReadPixels(view->renderer, &margin, SDL_PIXELFORMAT_RGBA32, left, 4) == 0 &&
            SDL_RenderReadPixels(view->renderer, &content, SDL_PIXELFORMAT_RGBA32, red, 4) == 0 &&
            left[0] == 0 && left[1] == 0 && left[2] == 0 && red[0] == 255 && red[1] == 0 && red[2] == 0 &&
            fvm_get_global(context, "Stage", &stage) == FVM_OK && stage.type == FVM_VALUE_OBJECT &&
            fvm_value_string(&mode, "noScale") == FVM_OK &&
            fvm_object_set(context, stage.object, "scaleMode", &mode) == FVM_OK &&
            fvm_desktop_window_sync_stage(view, context) == FVM_OK &&
            fvm_object_get(context, stage.object, "width", &width) == FVM_OK &&
            width.type == FVM_VALUE_NUMBER && width.number == 6 &&
            view->stage_layout.x == 2 && view->stage_layout.y == 1 && view->stage_layout.scale_x == 1;
    }
    if (passed)
    {
        passed = fvm_desktop_window_stage_raster(view, &raster, &viewport) &&
            raster.width == 6 && raster.height == 4 && viewport.x0 == 2 && viewport.y0 == 1;
    }
    if (passed)
    {
        viewport.x0 = 0;
        viewport.y0 = 0;
        passed = fvm_value_string(&mode, "showAll") == FVM_OK &&
            fvm_object_set(context, stage.object, "scaleMode", &mode) == FVM_OK &&
            fvm_desktop_window_sync_stage(view, context) == FVM_OK &&
            fvm_desktop_window_stage_raster(view, &raster, &viewport) &&
            raster.width == 2 && raster.height == 2 && viewport.x0 == 0 && viewport.y0 == 0;
    }
    if (passed)
    {
        fvm_desktop_window_host_input(view, 1);
        passed = fvm_desktop_window_follow_size(view, 1, 1, 960, 640) &&
            fvm_value_string(&mode, "noScale") == FVM_OK &&
            fvm_object_set(context, stage.object, "scaleMode", &mode) == FVM_OK &&
            fvm_desktop_window_sync_stage(view, context) == FVM_OK && !view->classic_stage;
        SDL_SetWindowSize(view->window, 9, 7);
        passed = passed && fvm_desktop_window_sync_stage(view, context) == FVM_OK &&
            fvm_object_get(context, stage.object, "width", &width) == FVM_OK &&
            width.type == FVM_VALUE_NUMBER && width.number == 9 &&
            fvm_object_get(context, stage.object, "height", &width) == FVM_OK &&
            width.type == FVM_VALUE_NUMBER && width.number == 7 && !view->classic_stage;
        fvm_desktop_window_host_input(view, 0);
        passed = fvm_desktop_window_follow_size(view, 0, 0, 0, 0) && passed;
    }
    free(raster.pixels);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!passed)
    {
        fputs("Classic Stage layout, viewport or pointer mapping failed\n", stderr);
    }
    return passed;
}

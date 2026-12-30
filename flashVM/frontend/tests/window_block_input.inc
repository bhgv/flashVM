/* Copyright (c) 2026 bhgv
 * EN: Exclusive delegated guest input, real SDL queue.
 * RU: Исключительный делегированный ввод, настоящая очередь SDL.
 */


/* EN: Assert pending local events are cleared and new local events ignored,
 * but the window still processes host lifecycle. Restore standalone delivery.
 * RU: Старые локальные события удалены, новые игнорируются, жизненный цикл
 * окна сохраняется. Восстановить автономную доставку. */
static int check_delegated_input(FVM_DesktopWindow *view)
{
    SDL_Event event;
    FVM_DesktopHostEvent extra;
    FVM_DesktopInput input;
    fvm_desktop_window_host_input(view, 1);
    memset(&event, 0, sizeof(event));
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = SDLK_RIGHT;
    if (SDL_PushEvent(&event) != 1 || !fvm_desktop_window_events(view, 0) || !view->event_count)
    {
        return 0;
    }
    fvm_desktop_window_block_guest_input(view, 1);
    fvm_desktop_window_host_input(view, 1);
    if (view->event_count || view->direct_input || SDL_PushEvent(&event) != 1)
    {
        return 0;
    }
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    if (SDL_PushEvent(&event) != 1)
    {
        return 0;
    }
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEWHEEL;
    event.wheel.y = 1;
    if (SDL_PushEvent(&event) != 1)
    {
        return 0;
    }
    memset(&event, 0, sizeof(event));
    event.type = SDL_TEXTINPUT;
    strcpy(event.text.text, "a");
    if (SDL_PushEvent(&event) != 1 ||
        !post_contact(SDL_FINGERDOWN, 9, 0.25f) || !post_contact(SDL_FINGERUP, 9, 0.25f) ||
        !fvm_desktop_window_events(view, 0) || fvm_desktop_window_take_input(view, 0, &extra))
    {
        return 0;
    }
    fvm_desktop_window_input(view, &input);
    if (input.right || input.buttons || input.key_down || view->touch_active)
    {
        return 0;
    }
    fvm_desktop_window_block_guest_input(view, 0);
    fvm_desktop_window_host_input(view, 1);
    memset(&event, 0, sizeof(event));
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = SDLK_RIGHT;
    if (SDL_PushEvent(&event) != 1 || !fvm_desktop_window_events(view, 0) ||
        !fvm_desktop_window_take_input(view, 0, &extra) || extra.kind != FVM_DESKTOP_EVENT_KEY)
    {
        return 0;
    }
    fvm_desktop_window_host_input(view, 0);
    return 1;
}

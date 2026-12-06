/* Copyright (c) 2026 bhgv
 * EN: Check contact transitions in the real window's SDL event FIFO.
 * RU: Проверка переходов контактов в очереди SDL настоящего окна.
 */


/* EN: Post a synthetic touch on one device with valid normalized coordinates.
 * RU: Передать касание одного устройства с нормализованными координатами. */
static int post_contact(Uint32 type, SDL_FingerID id, float x)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = type;
    event.tfinger.touchId = 901;
    event.tfinger.fingerId = id;
    event.tfinger.x = x;
    event.tfinger.y = 0.5f;
    return SDL_PushEvent(&event) == 1;
}


/* EN: Consume one native transition with its expected host fields.
 * RU: Снять событие с ожидаемыми полями интерфейса ввода. */
static int expect_contact(FVM_DesktopWindow *view, unsigned kind, unsigned code, int phase, double x)
{
    FVM_DesktopHostEvent event;
    if (!fvm_desktop_window_take_input(view, 0, &event))
    {
        fprintf(stderr, "missing contact transition %u/%u/%d\n", kind, code, phase);
        return 0;
    }
    if (event.kind != kind || event.code != code || event.phase != phase || fabs(event.x - x) > 0.001)
    {
        fprintf(stderr, "contact transition %u/%u/%d at %.3f, expected %u/%u/%d at %.3f\n",
            event.kind, event.code, event.phase, event.x, kind, code, phase, x);
        return 0;
    }
    return 1;
}


/* EN: Check two-contact drag, pinch handoff, three-contact anchor and quiet releases.
 * RU: Проверить перенос двумя пальцами, переход к масштабу, якорь трёх пальцев и отпускание. */
static int check_contacts(FVM_DesktopWindow *view)
{
    FVM_DesktopHostEvent extra;
    fvm_desktop_window_host_input(view, 1);
    if (!post_contact(SDL_FINGERDOWN, 1, 0.25f) || !post_contact(SDL_FINGERDOWN, 2, 0.5f) ||
        !post_contact(SDL_FINGERMOTION, 1, 0.255f) || !post_contact(SDL_FINGERMOTION, 2, 0.6f) ||
        !post_contact(SDL_FINGERMOTION, 2, 0.62f) || !post_contact(SDL_FINGERUP, 2, 0.62f) ||
        !post_contact(SDL_FINGERMOTION, 1, 0.3f) ||
        !post_contact(SDL_FINGERUP, 1, 0.3f) || !fvm_desktop_window_events(view, 0) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_MOUSE, FVM_DESKTOP_BUTTON_LEFT, FVM_MOUSE_EVENT_DOWN, 0.5) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, FVM_DESKTOP_TOUCH_CANCEL, 3, 0.5) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, 2, 1, 0.75) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, 2, 2, 0.855) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, FVM_DESKTOP_TOUCH_CANCEL, 3, 0.875) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, FVM_DESKTOP_TOUCH_GROW, 1, 0.875) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, 2, 3, 0.875) ||
        fvm_desktop_window_take_input(view, 0, &extra))
    {
        return 0;
    }
    if (!post_contact(SDL_FINGERDOWN, 1, 0.2f) || !post_contact(SDL_FINGERDOWN, 2, 0.4f) ||
        !post_contact(SDL_FINGERDOWN, 3, 0.6f) || !post_contact(SDL_FINGERMOTION, 3, 0.7f) ||
        !post_contact(SDL_FINGERMOTION, 3, 0.9f) || !post_contact(SDL_FINGERUP, 2, 0.4f) ||
        !post_contact(SDL_FINGERUP, 1, 0.2f) || !post_contact(SDL_FINGERUP, 3, 0.9f) ||
        !fvm_desktop_window_events(view, 0) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_MOUSE, FVM_DESKTOP_BUTTON_LEFT, FVM_MOUSE_EVENT_DOWN, 0.4) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, FVM_DESKTOP_TOUCH_CANCEL, 3, 0.4) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, 2, 1, 0.6) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, FVM_DESKTOP_TOUCH_CANCEL, 3, 0.6) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, 3, 1, 0.4) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, 3, 2, 0.6) ||
        !expect_contact(view, FVM_DESKTOP_EVENT_TOUCH, 3, 3, 0.6) ||
        fvm_desktop_window_take_input(view, 0, &extra))
    {
        return 0;
    }
    fvm_desktop_window_host_input(view, 0);
    return 1;
}

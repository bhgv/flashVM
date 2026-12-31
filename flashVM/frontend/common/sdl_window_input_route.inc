/* Copyright (c) 2026 bhgv
 * EN: Clear native state at a paired input route boundary.
 * RU: Сброс нативного состояния на границе смены парного ввода.
 */

/* EN: Drop already queued guest-device events at the authority boundary.
 * Preserve close, resize, wake, chooser/other-window and other host events.
 * RU: Удалить уже накопленные события гостя на границе смены источника.
 * Сохранить close, resize, wake, диалоги/другие окна и события хоста. */
static int SDLCALL discard_route_event(void *data, SDL_Event *event)
{
    FVM_DesktopWindow *view = data;
    if (!belongs_to_window(view, event))
    {
        return 1;
    }
    switch (event->type)
    {
    case SDL_KEYDOWN:
    case SDL_KEYUP:
    case SDL_TEXTINPUT:
    case SDL_TEXTEDITING:
    case SDL_MOUSEMOTION:
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
    case SDL_MOUSEWHEEL:
    case SDL_FINGERDOWN:
    case SDL_FINGERMOTION:
    case SDL_FINGERUP:
        return 0;
#if SDL_VERSION_ATLEAST(2, 0, 22)
    case SDL_TEXTEDITING_EXT:
        SDL_free(event->editExt.text);
        return 0;
#endif
    default:
        return 1;
    }
}


/* EN/RU: See window.h. / См. window.h. */
void fvm_desktop_window_block_guest_input(FVM_DesktopWindow *view, int enabled)
{
    if (view && view->guest_input_blocked != (enabled != 0))
    {
        /* EN: Fence both the native OS queue and the copied owner queue.
         * RU: Отсечь нативную очередь ОС и копированную очередь владельца. */
        SDL_PumpEvents();
        SDL_FilterEvents(discard_route_event, view);
        view->guest_input_blocked = enabled != 0;
        view->input_fenced = !enabled;
        view->touch_active = 0;
        view->drag_motion = 0;
        memset(&view->touch, 0, sizeof(view->touch));
        reset_pending_input(view);
        /* EN: VM composition is cancelled by the owner handover, not a
         * later stale local packet. RU: Композицию отменяет владелец при смене. */
        view->composition_active = view->composition_reset = 0;
        ++view->event_epoch;
        memset(&view->input, 0, sizeof(view->input));
        view->input.keyboard.struct_size = sizeof(view->input.keyboard);
        window_text_input(view, 0);
    }
}



/* EN: After returning to direct input, reject releases of old buttons/keys.
 * Standalone windows retain their original event semantics.
 * RU: После возврата к прямому вводу не выдавать отпускания старых кнопок
 * и клавиш. Семантика автономных окон не меняется. */
static int route_button_allowed(const FVM_DesktopWindow *view, unsigned int bit, int down)
{
    return !view->input_fenced || !bit ||
        (down != ((view->input.buttons & bit) != 0));
}


/* EN: Reject an orphan release or repeat without an admitted key down.
 * RU: Игнорировать старое отпускание или повтор без допущенного нажатия. */
static int route_key_allowed(const FVM_DesktopWindow *view, unsigned int key, int down, int repeat)
{
    return !view->input_fenced || !key || view->input.keyboard.down[key] ||
        (down && !repeat);
}

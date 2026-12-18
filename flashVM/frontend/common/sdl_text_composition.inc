/* Copyright (c) 2026 bhgv
 * EN: Route SDL preedit and final text through the movie input FIFO.
 * RU: Доставлять редактируемую строку SDL и подтверждённый текст через очередь ввода фильма.
 */
#define FVM_DESKTOP_EVENT_COMPOSITION 9U /* Private window event carrying an SDL editing packet. */


/* EN: Drop queued packets and request cancellation when the owner next pumps.
 * RU: Удалить пакеты из очереди и запросить отмену при следующей доставке владельцу. */
static void reset_pending_input(FVM_DesktopWindow *view)
{
    size_t i;
    for (i = 0; i < view->event_count; ++i)
    {
        const size_t slot = (view->event_head + i) % FVM_DESKTOP_PENDING_EVENTS;
        SDL_free(view->pending_events[slot].extended_composition);
    }
    view->event_count = view->event_head = 0;
    view->composition_reset = view->composition_active;
}


/* EN: Classic Flash fullscreen accepts navigation keys only.
 * RU: Полноэкранный режим Flash принимает только клавиши навигации. */
static int blocked_text_input(FVM_DesktopWindow *view)
{
    return view->stage_fullscreen_native && (SDL_GetWindowFlags(view->window) & SDL_WINDOW_FULLSCREEN);
}


/* EN: Leave text editing to the embedding scene in direct input mode.
 * RU: Оставить обработку композиции встроенной сцене в режиме прямого ввода. */
static int accepts_composition(FVM_DesktopWindow *view)
{
    return !view->direct_input && !view->background && !view->text_unfocused && !blocked_text_input(view);
}


/* EN: Copy the inline packet or take ownership of SDL's extended buffer.
 * RU: Скопировать встроенный пакет либо принять владение расширенным буфером SDL. */
static void queue_composition(FVM_DesktopWindow *view, const char *inline_text, char *extended)
{
    FVM_DesktopEvent *queued;
    queued = queue_input(view, FVM_DESKTOP_EVENT_COMPOSITION, FVM_MOUSE_EVENT_MOVE, 0, 0);
    if (!queued)
    {
        SDL_free(extended);
        return;
    }
    if (inline_text)
    {
        memcpy(queued->text, inline_text, sizeof(queued->text) - 1);
        queued->text[sizeof(queued->text) - 1] = '\0';
    }
    queued->extended_composition = extended;
}


/* EN: Forget the unfinished reading on both owner sides.
 * RU: Сбросить незавершённую строку чтения с обеих сторон. */
static FVM_Result cancel_composition(FVM_DesktopWindow *view, FVM_Context *context)
{
    view->composition_active = view->composition_reset = 0;
    return fvm_input_dispatch_composition(context, FVM_TEXT_COMPOSITION_CANCEL, NULL, 0);
}


/* EN: Allow SDL's empty editing packet before a final text packet in the same batch.
 * RU: Учесть пустой пакет редактирования SDL перед итоговым текстом в одной порции событий. */
static FVM_Result deliver_text_packet(FVM_DesktopWindow *view, FVM_Context *context,
                                      const FVM_DesktopEvent *event, int *ended)
{
    const char *text = event->extended_composition ? event->extended_composition : event->text;
    const size_t size = strlen(text);
    if (event->kind == FVM_DESKTOP_EVENT_COMPOSITION)
    {
        *ended = size == 0 && view->composition_active;
        if (!size)
        {
            return FVM_OK;
        }
        view->composition_active = 1;
        return fvm_input_dispatch_composition(context, FVM_TEXT_COMPOSITION_UPDATE, text, size);
    }
    *ended = 0;
    if (view->composition_active)
    {
        view->composition_active = 0;
        return fvm_input_dispatch_composition(context, FVM_TEXT_COMPOSITION_COMMIT, text, size);
    }
    return fvm_input_dispatch_text(context, text, size);
}

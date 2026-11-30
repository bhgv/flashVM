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

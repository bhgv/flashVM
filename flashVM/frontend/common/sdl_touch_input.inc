/* Copyright (c) 2026 bhgv
 * EN: Turn SDL contacts into copied pointer and multi-contact transitions.
 * RU: Преобразование контактов SDL в копии событий указателя и жестов.
 */

/* EN: Project a normalized position into the current logical canvas.
 * RU: Перевести нормализованную позицию в координаты текущего холста. */
static void touch_position(FVM_DesktopWindow *view, double x, double y, int width, int height)
{
    x *= width;
    y *= height;
    view->input.x = x < 0 ? 0 : x >= width ? width - 1 : x;
    view->input.y = y < 0 ? 0 : y >= height ? height - 1 : y;
}


/* EN: Copy a gesture phase at the given normalized position into the owner FIFO.
 * RU: Поставить фазу жеста с указанной нормализованной позицией в очередь владельца. */
static void queue_touch(FVM_DesktopWindow *view, unsigned code, int phase, Uint32 now)
{
    FVM_DesktopEvent *queued;
    if (!view->direct_input && code != FVM_DESKTOP_TOUCH_CANCEL &&
        code != FVM_DESKTOP_TOUCH_GROW && code != FVM_DESKTOP_TOUCH_SHRINK)
    {
        return;
    }
    if (phase == 2 && view->event_count)
    {
        size_t last = (view->event_head + view->event_count - 1) % FVM_DESKTOP_PENDING_EVENTS;
        queued = &view->pending_events[last];
        if (queued->kind == FVM_DESKTOP_EVENT_TOUCH && queued->code == code && queued->pressed == phase)
        {
            queued->x = view->input.x;
            queued->y = view->input.y;
            queued->time_ms = now;
            return;
        }
    }
    queued = queue_input(view, FVM_DESKTOP_EVENT_TOUCH, FVM_MOUSE_EVENT_MOVE, phase, 0);
    if (queued)
    {
        queued->code = code;
        queued->time_ms = now;
    }
}


/* EN: Deliver a stage-controlled pinch as a zoom wheel step with a temporary Control modifier.
 * RU: Доставить жест масштаба сцены как шаг колеса с временным модификатором Control. */
static FVM_Result deliver_stage_touch(FVM_Context *context, unsigned code, double x, double y)
{
    FVM_KeyboardState saved;
    FVM_KeyboardState zoom;
    FVM_Result result, restored;
    if (code == FVM_DESKTOP_TOUCH_CANCEL)
    {
        return fvm_input_cancel_primary_pointer(context);
    }
    memset(&saved, 0, sizeof(saved));
    saved.struct_size = sizeof(saved);
    result = fvm_input_get_keyboard(context, &saved);
    if (result != FVM_OK)
    {
        return result;
    }
    zoom = saved;
    zoom.down[FVM_KEY_CONTROL] = 1;
    result = fvm_input_set_keyboard(context, &zoom);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_input_dispatch_mouse_wheel(context,
        code == FVM_DESKTOP_TOUCH_GROW ? FVM_DESKTOP_WHEEL_LINES_PER_UNIT : -FVM_DESKTOP_WHEEL_LINES_PER_UNIT, x, y);
    restored = fvm_input_set_keyboard(context, &saved);
    return result == FVM_OK ? restored : result;
}


/* EN: Accept one event on the active device. Unknown releases and duplicate downs
 * leave contact state untouched. The first release ends a group without new taps.
 * RU: Принять событие активного устройства. Лишние нажатия и отпускания
 * игнорируются. Первое отпускание завершает общий жест без новых одиночных. */
static void direct_touch(FVM_DesktopWindow *view, const SDL_TouchFingerEvent *event, int width, int height)
{
    DesktopTouch *touch = &view->touch;
    DesktopContact *slot = NULL;
    DesktopContact *empty = NULL;
    double x = 0, y = 0, first_x = 0, first_y = 0;
    unsigned i, members = 0;
    unsigned mode;
    int down = event->type == SDL_FINGERDOWN;
    int up = event->type == SDL_FINGERUP;
    if ((touch->count && event->touchId != touch->device) ||
        (!touch->count && (view->input.buttons & FVM_DESKTOP_BUTTON_LEFT)))
    {
        return;
    }
    for (i = 0; i < FVM_TOUCH_SLOTS; ++i)
    {
        DesktopContact *contact = &touch->contacts[i];
        if (contact->active && contact->id == event->fingerId)
        {
            slot = contact;
        }
        if (!contact->active && !empty)
        {
            empty = contact;
        }
    }
    if ((down && (slot || !empty)) || (!down && !slot))
    {
        return;
    }
    if (down)
    {
        slot = empty;
        slot->id = event->fingerId;
        slot->active = 1;
        if (!touch->count)
        {
            touch->device = event->touchId;
            touch->first_x = event->x;
            touch->first_y = event->y;
        }
        ++touch->count;
        if (touch->count == 1 || touch->mode)
        {
            if (touch->mode)
            {
                touch_position(view, touch->last_x, touch->last_y, width, height);
                queue_touch(view, FVM_DESKTOP_TOUCH_CANCEL, 3, event->timestamp);
            }
            touch->mode = touch->count <= 3 ? touch->count : 0;
            touch->scaling = 0;
        }
    }
    slot->x = event->x;
    slot->y = event->y;
    mode = touch->mode;
    if (up)
    {
        slot->active = 0;
        --touch->count;
        touch->mode = 0;
        touch->scaling = 0;
    }
    view->touch_active = touch->count != 0;
    view->input.buttons &= ~FVM_DESKTOP_BUTTON_LEFT;
    if (!mode)
    {
        return;
    }
    if (mode == 1)
    {
        FVM_MouseEventType type = down ? FVM_MOUSE_EVENT_DOWN : up ? FVM_MOUSE_EVENT_UP : FVM_MOUSE_EVENT_MOVE;
        touch->last_x = slot->x;
        touch->last_y = slot->y;
        touch_position(view, slot->x, slot->y, width, height);
        if (!up)
        {
            view->input.buttons |= FVM_DESKTOP_BUTTON_LEFT;
        }
        if (down)
        {
            ++view->input.clicks;
        }
        queue_pointer(view, type, FVM_DESKTOP_BUTTON_LEFT, event->timestamp, 1);
        return;
    }
    if (up)
    {
        touch_position(view, touch->last_x, touch->last_y, width, height);
        queue_touch(view, mode, 3, event->timestamp);
        return;
    }
    for (i = 0; i < FVM_TOUCH_SLOTS; ++i)
    {
        const DesktopContact *contact = &touch->contacts[i];
        if (contact->active)
        {
            if (!members++)
            {
                first_x = contact->x;
                first_y = contact->y;
            }
            x += contact->x;
            y += contact->y;
        }
    }
    x /= mode;
    y /= mode;
    if (mode == 2)
    {
        const double dx = first_x - x;
        const double dy = first_y - y;
        const double distance = sqrt(dx * dx + dy * dy);
        double span = 2 * distance;
        if (down)
        {
            touch->span = span;
            touch->scale_candidate = 0;
            touch->span_x = distance > 0 ? dx / distance : 0;
            touch->span_y = distance > 0 ? dy / distance : 0;
        }
        else
        {
            if (!touch->scaling)
            {
                /* SDL reports each finger separately. Project onto the initial
                 * contact axis to admit pinch during a briefly skewed slide.
                 * SDL сообщает о пальцах по очереди. Для допуска щипка
                 * проецировать контакты на исходную ось. */
                if (touch->span_x || touch->span_y)
                {
                    span = 2 * fabs(dx * touch->span_x + dy * touch->span_y);
                }
            }
            if (fabs(span - touch->span) >= FVM_TOUCH_STEP)
            {
                const int direction = span > touch->span ? 1 : -1;
                /* EN: Confirm a span change on two samples. Parallel movement can
                 * temporarily stretch the span until SDL reports the other finger.
                 * RU: Подтвердить изменение расстояния двумя отсчётами. При сдвиге
                 * расстояние временно меняется до события второго пальца. */
                if (touch->scaling || touch->scale_candidate == direction)
                {
                    touch_position(view, x, y, width, height);
                    if (!touch->scaling && view->direct_input)
                    {
                        queue_touch(view, FVM_DESKTOP_TOUCH_CANCEL, 3, event->timestamp);
                    }
                    queue_touch(view, direction > 0 ? FVM_DESKTOP_TOUCH_GROW : FVM_DESKTOP_TOUCH_SHRINK,
                                1, event->timestamp);
                    touch->span = 2 * distance;
                    touch->scaling = 1;
                }
                touch->scale_candidate = direction;
            }
            else
            {
                touch->scale_candidate = 0;
            }
        }
    }
    else
    {
        if (down)
        {
            touch->anchor_x = x;
            touch->anchor_y = y;
        }
        x += touch->first_x - touch->anchor_x;
        y += touch->first_y - touch->anchor_y;
    }
    touch->last_x = x;
    touch->last_y = y;
    if (!touch->scaling)
    {
        touch_position(view, x, y, width, height);
        queue_touch(view, mode, down ? 1 : 2, event->timestamp);
    }
}

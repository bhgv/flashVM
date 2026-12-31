/* Copyright (c) 2026 bhgv
 * EN: SDL input adapter. The SWF owns layout and scroll quantization.
 * RU: Адаптер ввода SDL. Компоновкой и шагом прокрутки владеет SWF.
 */


/* EN: Forward bounded pixel motion to the script without interpreting layout.
 * RU: Передать ограниченное движение в пикселях без интерпретации компоновки. */
static FVM_Result send_pan(FVM_FileWindow *panel, double pixels)
{
    char value[32];
    int bounded;
    if (panel->authority || !pixels)
    {
        return FVM_OK;
    }
    bounded = pixels > 6000.0 ? 6000 : pixels < -6000.0 ? -6000 : (int)pixels;
    snprintf(value, sizeof(value), "%d", bounded);
    return command(panel, "pan", value);
}


/* EN: Track two distinct fingers; displacements contribute half of each
 * contact's motion to the centroid. A gesture never triggers a row click.
 * RU: Учитывать два разных контакта, половина каждого смещения сдвигает
 * центр. Жест не инициирует выбор строки. */
static FVM_Result contact(FVM_FileWindow *panel, const SDL_TouchFingerEvent *event)
{
    unsigned int i;
    for (i = 0; i < panel->finger_count && panel->fingers[i] != event->fingerId; ++i)
    {
    }
    if ((panel->finger_count && event->touchId != panel->touch_device) || event->touchId == SDL_MOUSE_TOUCHID || !(event->y >= 0.0f && event->y <= 1.0f) ||
        !(event->x >= 0.0f && event->x <= 1.0f))
    {
        return FVM_OK;
    }
    if (event->type == SDL_FINGERDOWN && i == panel->finger_count && i < 2)
    {
        if (!panel->finger_count)
        {
            panel->touch_device = event->touchId;
            panel->touch_x = event->x;
            panel->touch_y = event->y;
        }
        panel->fingers[i] = event->fingerId;
        panel->finger_y[i] = event->y;
        ++panel->finger_count;
        if (panel->finger_count == 2)
        {
            panel->touch_pan = 1;
        }
    }
    else if (i < panel->finger_count && event->type == SDL_FINGERUP)
    {
        FVM_Result result = FVM_OK;
        if (!panel->touch_pan && panel->finger_count == 1 &&
            event->x - panel->touch_x < 0.02f && panel->touch_x - event->x < 0.02f &&
            event->y - panel->touch_y < 0.02f && panel->touch_y - event->y < 0.02f)
        {
            int x = (int)(event->x * (PANEL_WIDTH - 1));
            int y = (int)(event->y * (PANEL_HEIGHT - 1));
            result = fvm_input_dispatch_mouse(panel->context, FVM_MOUSE_EVENT_MOVE, x, y);
            if (result == FVM_OK)
            {
                result = fvm_input_dispatch_mouse(panel->context, FVM_MOUSE_EVENT_DOWN, x, y);
            }
            if (result == FVM_OK)
            {
                result = fvm_input_dispatch_mouse(panel->context, FVM_MOUSE_EVENT_UP, x, y);
            }
        }
        --panel->finger_count;
        panel->fingers[i] = panel->fingers[panel->finger_count];
        panel->finger_y[i] = panel->finger_y[panel->finger_count];
        if (!panel->finger_count)
        {
            panel->touch_pan = 0;
        }
        return result;
    }
    else if (i < panel->finger_count && event->type == SDL_FINGERMOTION)
    {
        double dy = panel->finger_y[i] - event->y;
        panel->finger_y[i] = event->y;
        if (panel->finger_count == 2)
        {
            return send_pan(panel, dy * PANEL_HEIGHT / 2.0);
        }
        if (event->x - panel->touch_x >= 0.02f || panel->touch_x - event->x >= 0.02f ||
            event->y - panel->touch_y >= 0.02f || panel->touch_y - event->y >= 0.02f)
        {
            panel->touch_pan = 1;
        }
    }
    return FVM_OK;
}


/* EN: Consume events only for the dialog. No reentry into the calling VM.
 * RU: Забрать только события диалога. Повторного входа в исходную VM нет. */
int fvm_file_window_event(FVM_FileWindow *panel, const SDL_Event *event)
{
    Uint32 id = SDL_GetWindowID(panel->window);
    FVM_Result result = FVM_OK;
    if (event->type == SDL_WINDOWEVENT && event->window.windowID == id)
    {
        if (event->window.event == SDL_WINDOWEVENT_FOCUS_LOST)
        {
            panel->middle = 0;
            panel->finger_count = 0;
            panel->touch_pan = 0;
        }
        if (event->window.event == SDL_WINDOWEVENT_CLOSE)
        {
            panel->state = DISMISS;
        }
    }
    else if (!panel->state && event->type == SDL_KEYDOWN && event->key.windowID == id)
    {
        result = key_down(panel, &event->key);
    }
    else if (!panel->state && event->type == SDL_TEXTINPUT && event->text.windowID == id)
    {
        result = command(panel, "text", event->text.text);
    }
    else if (!panel->state && event->type == SDL_MOUSEWHEEL && event->wheel.windowID == id)
    {
        int direction = event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? 1 : -1;
        double pixels = (double)event->wheel.y * 60.0 * direction;
        result = send_pan(panel, pixels);
    }
    else if (!panel->state && event->type == SDL_MOUSEMOTION && event->motion.windowID == id)
    {
        if (panel->middle)
        {
            result = send_pan(panel, -(double)event->motion.yrel);
        }
        else if (event->motion.which != SDL_TOUCH_MOUSEID)
        {
            result = fvm_input_dispatch_mouse(panel->context, FVM_MOUSE_EVENT_MOVE, event->motion.x, event->motion.y);
        }
    }
    else if (!panel->state && (event->type == SDL_FINGERDOWN || event->type == SDL_FINGERUP ||
        event->type == SDL_FINGERMOTION) && event->tfinger.windowID == id)
    {
        result = contact(panel, &event->tfinger);
    }
    else if (!panel->state && (event->type == SDL_MOUSEBUTTONDOWN || event->type == SDL_MOUSEBUTTONUP) &&
        event->button.windowID == id && event->button.button == SDL_BUTTON_MIDDLE)
    {
        panel->middle = event->type == SDL_MOUSEBUTTONDOWN;
    }
    else if (!panel->state && (event->type == SDL_MOUSEBUTTONDOWN || event->type == SDL_MOUSEBUTTONUP) &&
        event->button.windowID == id && event->button.button == SDL_BUTTON_LEFT)
    {
        if (event->button.which != SDL_TOUCH_MOUSEID)
        {
            result = fvm_input_dispatch_mouse(panel->context,
                event->type == SDL_MOUSEBUTTONDOWN ? FVM_MOUSE_EVENT_DOWN : FVM_MOUSE_EVENT_UP,
                event->button.x, event->button.y);
        }
    }
    else
    {
        return 0;
    }
    if (result != FVM_OK)
    {
        fprintf(stderr, "FileWindow: input / ввод (%d)\n", (int)result);
        panel->state = DISMISS;
    }
    panel->dirty = 1;
    return 1;
}

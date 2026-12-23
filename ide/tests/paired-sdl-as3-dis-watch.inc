/* Copyright (c) 2026 bhgv
 * EN: Edit a retained Dis scalar through the real Watch panel and observe the resumed task.
 * RU: Изменить скаляр удерживаемой задачи Dis через Watch и проверить возобновлённую задачу.
 */

/* EN: Locate an expected row and value using the copied Watch clipboard payload.
 * RU: Найти ожидаемую строку со значением через текст Watch в буфере обмена. */
static int watch_row(const char *expected)
{
    char *text = SDL_GetClipboardText();
    int number = -1;
    if (text != NULL)
    {
        const char *row = strchr(text, '\n');
        int index = 0;
        const size_t count = strlen(expected);
        while (row != NULL)
        {
            ++row;
            const char *actual = row + strspn(row, "> ");
            if (strncmp(actual, expected, count) == 0 &&
                (expected[count - 1] == ' ' || actual[count] == '\n'))
            {
                number = index;
                break;
            }
            row = strchr(row, '\n');
            ++index;
        }
        SDL_free(text);
    }
    return number;
}


/* EN: Use the selected row menu or its keyboard equivalent, without changing row focus.
 * RU: Выбрать команду строки в меню либо с клавиатуры, сохраняя выбор строки. */
static void watch_value_action(int row, SDL_Keycode key, SDL_Scancode scan, Uint16 modifiers)
{
    if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
    {
        click(918, 200);
        click(665 + (row % 2) * 115, 204 + (row / 2) * 32);
    }
    else
    {
        chord(key, scan, modifiers);
    }
}


/* EN: Exercise retained paths using the visible Pins submenu or the equivalent chord.
 * RU: Проверить закрепления через видимое меню путей или соответствующее сочетание клавиш. */
static void watch_pin_action(int row, SDL_Keycode key, SDL_Scancode scan)
{
    if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
    {
        click(918, 168);
        click(642 + (row % 2) * 129, 172 + (row / 2) * 32);
    }
    else
    {
        chord(key, scan, KMOD_CTRL);
    }
}


/* EN: Confirm the exact single value published to the native clipboard.
 * RU: Сверить точное значение в системном буфере обмена. */
static int watch_copied_value(const char *expected)
{
    char *text = SDL_GetClipboardText();
    const int copied = text != NULL && !strcmp(text, expected);
    SDL_free(text);
    return copied;
}


/* EN: Acknowledge a visual state before sending the next physical input.
 * RU: Дождаться видимого состояния перед отправкой следующего события ввода. */
static void edit_watch(SDL_Renderer *renderer)
{
    static int checked_format; /* Preserve the ordinary write test after checking display-only operations. */
    static int canceled;  /* Reopen the same scalar after canceling a shelf edit. */
    static int restarted; /* Recheck the initialized scalar in the replacement task. */
    const int restart = getenv("FVM_RESTART_DURING_WATCH_EDIT") != NULL;
    const int stop_during_write = getenv("FVM_STOP_DURING_WATCH_EDIT") != NULL;
    const unsigned int heading = pixel(renderer, 805, 72);
    const unsigned int editor = pixel(renderer, 805, 492);
    const unsigned int notice = pixel(renderer, 805, 521);
    int x, y;
    int row;
    uint32_t location;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 13, 61) != 0x30445b)
        {
            return;
        }
        click(25, 61);
        break;
    case 1:
        if (pixel(renderer, 85, 61) != 0x30445b)
        {
            return;
        }
        click(110, 63);
        break;
    case 2:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/probe.b", 0);
        break;
    case 3:
        if (!title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y))
        {
            return;
        }
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        break;
    case 4:
        first_stop = stopped_location(renderer);
        if (!first_stop)
        {
            return;
        }
        inspector_action(3, SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        break;
    case 5:
        if (!stopped_location(renderer) || stopped_location(renderer) == first_stop)
        {
            return;
        }
        inspector_action(0, SDLK_F12, SDL_SCANCODE_F12, KMOD_CTRL);
        break;
    case 6:
        if (heading != 0x506178)
        {
            return;
        }
        puts("PASS AS3 opened the retained Dis Watch graph");
        inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 7:
        row = watch_row("count  word  0x29");
        if (row < 0)
        {
            inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return;
        }
        if (restarted)
        {
            puts("PASS restarted Dis task initialized its own Watch scalar");
            click(315, 552);
            step = 14;
            break;
        }
        for (int index = 0; index < row; ++index)
        {
            inspector_action(1, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        }
        if (!checked_format && getenv("FVM_REPLAY_DIS_FORMAT") != NULL)
        {
            checked_format = 1;
            watch_value_action(1, SDLK_1, SDL_SCANCODE_1, KMOD_CTRL);
            watch_value_action(4, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL | KMOD_SHIFT);
            step = 22;
            return;
        }
        inspector_action(8, SDLK_F2, SDL_SCANCODE_F2, KMOD_NONE);
        break;
    case 8:
        if (editor != 0x32465b)
        {
            return;
        }
        if (!canceled && getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
        {
            canceled = 1;
            type_text("51");
            inspector_action(1, SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
            step = 21;
            return;
        }
        inspector_action(2, SDLK_a, SDL_SCANCODE_A, KMOD_CTRL);
        type_text("invalid");
        inspector_action(0, SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        break;
    case 9:
        if (notice != 0x673f48 || (stop_during_write && pixel(renderer, 301, 543) != 0x30445b))
        {
            return;
        }
        puts("PASS AS3 received a typed Dis Watch refusal");
        inspector_action(2, SDLK_a, SDL_SCANCODE_A, KMOD_CTRL);
        type_text("99");
        if (canceled)
        {
            inspector_action(2, SDLK_a, SDL_SCANCODE_A, KMOD_CTRL);
            inspector_action(4, SDLK_x, SDL_SCANCODE_X, KMOD_CTRL);
        }
        step = 20;
        return;
    case 22:
        if (!watch_copied_value("41"))
        {
            return;
        }
        watch_value_action(3, SDLK_3, SDL_SCANCODE_3, KMOD_CTRL);
        watch_value_action(4, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL | KMOD_SHIFT);
        break;
    case 23:
        if (!watch_copied_value("0b101001"))
        {
            return;
        }
        watch_value_action(5, SDLK_x, SDL_SCANCODE_X, KMOD_CTRL | KMOD_SHIFT);
        break;
    case 24:
        if (!watch_copied_value("count"))
        {
            return;
        }
        puts("PASS AS3 formatted and copied a Dis scalar and its path");
        watch_value_action(1, SDLK_1, SDL_SCANCODE_1, KMOD_CTRL);
        watch_pin_action(0, SDLK_6, SDL_SCANCODE_6);
        SDL_SetClipboardText("count - 5");
        watch_pin_action(4, SDLK_v, SDL_SCANCODE_V);
        step = 26;
        return;
    case 26:
        if (watch_row("= count - 5 = 36") < 0)
        {
            inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return;
        }
        SDL_SetClipboardText("(count + 1) * 2");
        watch_pin_action(4, SDLK_v, SDL_SCANCODE_V);
        inspector_action(8, SDLK_F2, SDL_SCANCODE_F2, KMOD_NONE);
        step = 7;
        break;
    case 21:
        if (editor == 0x32465b)
        {
            return;
        }
        inspector_action(8, SDLK_F2, SDL_SCANCODE_F2, KMOD_NONE);
        step = 8;
        return;
    case 20:
        if (canceled)
        {
            char *text = SDL_GetClipboardText();
            const int copied = text != NULL && !strcmp(text, "99");
            SDL_free(text);
            if (!copied)
            {
                return;
            }
            inspector_action(5, SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
        }
        step = 9;
        inspector_action(0, SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
        if (getenv("FVM_CLOSE_DURING_WATCH_EDIT") != NULL)
        {
            puts("PASS native close queued with a Dis scalar write");
            close_native_window(renderer);
            step = 18;
        }
        else if (restart)
        {
            SDL_SetClipboardText("");
            click(213, 552);
            puts("PASS Restart clicked with a retained Dis scalar write queued");
            step = 16;
        }
        else if (stop_during_write)
        {
            click(315, 552);
            puts("PASS Stop clicked with a retained Dis scalar write queued");
            step = 14;
        }
        break;
    case 10:
        if (heading != 0x506178 || editor == 0x32465b || notice == 0x673f48)
        {
            return;
        }
        inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 11:
        if (watch_row(checked_format ? "count  word  99" : "count  word  0x63") < 0)
        {
            inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return;
        }
        puts("PASS AS3 read back the edited Dis scalar from Watch");
        first_stop = stopped_location(renderer);
        inspector_action(10, SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        break;
    case 12:
        location = stopped_location(renderer);
        if (!location || location == first_stop)
        {
            return;
        }
        second_stop = location;
        inspector_action(10, SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        break;
    case 13:
        location = stopped_location(renderer);
        if (!location || location == second_stop)
        {
            return;
        }
        inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 14:
        if (watch_row(checked_format ? "count  word  100" : "count  word  0x64") < 0)
        {
            inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return;
        }
        puts("PASS AS3 stepped over an increment using the edited Dis scalar");
        if (checked_format)
        {
            if (watch_row("* count = 100  previous 99") < 0 || watch_row("= (count + 1) * 2 = 202  previous 200") < 0 ||
                watch_row("= count - 5 = 95  previous 94") < 0)
            {
                inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
                return;
            }
            inspector_action(1, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
            puts("PASS AS3 recomputed a retained Watch expression");
            watch_pin_action(1, SDLK_7, SDL_SCANCODE_7);
            watch_pin_action(2, SDLK_x, SDL_SCANCODE_X);
            /* EN/RU: Repaint after a clipboard-only action / перерисовать после копирования. */
            inspector_action(1, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
            step = 25;
            return;
        }
        inspector_action(13, SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        break;
    case 25:
        if (!watch_copied_value("99"))
        {
            return;
        }
        puts("PASS AS3 followed a pinned Dis path and copied its previous scalar");
        watch_pin_action(3, SDLK_8, SDL_SCANCODE_8);
        inspector_action(13, SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        step = 15;
        return;
    case 15:
        if (heading == 0x506178 || stopped_location(renderer))
        {
            return;
        }
        if (stop_during_write)
        {
            puts("PASS local Dis retired after the queued write and Stop");
        }
        click(25, 61);
        break;
    case 16:
        if (pixel(renderer, 85, 187) != 0x30445b)
        {
            return;
        }
        click(110, 187);
        break;
    case 17:
        if (heading == 0x506178 || !stopped_location(renderer))
        {
            return;
        }
        restarted = 1;
        first_stop = stopped_location(renderer);
        inspector_action(3, SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        step = 4;
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}

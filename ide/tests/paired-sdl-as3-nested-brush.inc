/* Copyright (c) 2026 bhgv
 * EN: Save a nested brush and frame script, then verify both in a fresh AS3 session.
 * RU: Сохранить мазок и скрипт кадра вложенного клипа и проверить их в новом сеансе AS3.
 */


/* EN: Request a redraw while waiting for asynchronous layout or file replies.
 * RU: Запросить перерисовку в ожидании раскладки или ответа на файловую операцию. */
static Uint32 SDLCALL nested_wake(Uint32 interval, void *unused)
{
    SDL_Event event = {0};
    (void)unused;
    event.type = SDL_MOUSEMOTION;
    event.motion.x = 997;
    event.motion.y = 595;
    post(&event);
    return interval;
}


/* EN: Wait for the shelf button to show its submenu. Retry a press ignored
 * during an asynchronous layout transition, without clicking an open menu.
 * RU: Дождаться открытия подменю. Повторить нажатие, пропущенное при смене
 * раскладки, не нажимая на уже открытое меню. */
static int nested_menu(SDL_Renderer *renderer, int y, Uint32 *requested)
{
    const unsigned color = pixel(renderer, 970, y + 4);
    const Uint32 now = SDL_GetTicks();
    if ((color >> 16) >= 240 && ((color >> 8) & 255) >= 176 && (color & 255) < 145)
    {
        return 1;
    }
    if (now - *requested >= 1500)
    {
        click(962, y);
        *requested = now;
    }
    return 0;
}


/* EN: Recognize the blue brush even when coverage mixes its edge with paper.
 * RU: Опознать синий мазок даже на сглаженном краю. */
static int nested_ink(SDL_Renderer *renderer, int x, int y)
{
    const unsigned color = pixel(renderer, x, y);
    const unsigned red = color >> 16;
    return (color & 255) > red + 65 && ((color >> 8) & 255) > red + 28;
}


/* EN: Advance the separate save/reopen replay after the requested UI transition.
 * RU: Выполнить следующий шаг сохранения или открытия после нужного изменения интерфейса. */
static void nested_brush(SDL_Renderer *renderer, const char *stage)
{
    static SDL_TimerID wake_timer; /* EN/RU: Input timer / таймер ввода. */
    static Uint32 menu_at; /* EN/RU: Last shelf press / последнее нажатие полки. */
    static Uint32 activated; /* EN/RU: Last window activation request / последний запрос активации. */
    static int phase; /* EN/RU: Replayed action / следующий шаг. */
    static Uint32 copied_at; /* EN/RU: Last Output copy request / последний запрос копирования вывода. */
    static int edit_y; /* EN/RU: Second stroke row / строка второго мазка. */
    const int reopen_saved = !strcmp(stage, "reopen");
    const int close_draft = !strcmp(stage, "cancel");
    const int confirm = pixel(renderer, 870, 52) == 0x293d53;
    const int prompt = pixel(renderer, 280, 160) == 0x293d53;
    const int current = phase;
    switch (phase)
    {
    case 0:
        if (!paint(renderer, 0xe04444)) { return; }
        wake_timer = SDL_AddTimer(250, nested_wake, NULL);
        if (wake_timer == 0) { exit(2); }
        click(962, 254);
        break;
    case 1:
        if (pixel(renderer, 738, 244) != 0x252b2e) { return; }
        shelf_click(790, 254);
        activated = SDL_GetTicks();
        break;
    case 2:
        if (pixel(renderer, 15, 304) != 0x6ba3be || SDL_GetTicks() - activated < 1000) { return; }
        click(962, 94);
        menu_at = SDL_GetTicks();
        break;
    case 3:
        if (!nested_menu(renderer, 94, &menu_at)) { return; }
        shelf_click(794, 94);
        break;
    case 4:
        ink_x = 620;
        ink_y = 510;
        if (pixel(renderer, 685, 399) != 0x6ba3be) { return; }
        if (close_draft)
        {
            shelf_click(962, 60);
            menu_at = SDL_GetTicks();
            phase = 7;
            break;
        }
        if (!reopen_saved)
        {
            if (pixel(renderer, ink_x, ink_y) != 0xffffff) { return; }
            drag(600, 670, ink_y);
            break;
        }
        if (!nested_ink(renderer, ink_x, ink_y)) { return; }
        edit_y = ink_y + 24;
        if (pixel(renderer, ink_x, edit_y) != 0xffffff) { return; }
        drag(600, 670, edit_y);
        phase = 19;
        break;
    case 5:
        if (!nested_ink(renderer, ink_x, ink_y)) { return; }
        shelf_click(962, 60);
        menu_at = SDL_GetTicks();
        break;
    case 6:
        if (!nested_menu(renderer, 62, &menu_at)) { return; }
        shelf_click(795, 62);
        break;
    case 7:
        artwork_notice = receipt(renderer);
        if (!artwork_notice) { return; }
        shelf_click(962, 60);
        menu_at = SDL_GetTicks();
        break;
    case 8:
        if (!nested_menu(renderer, 62, &menu_at)) { return; }
        shelf_click(795, 94);
        activated = SDL_GetTicks();
        break;
    case 9:
        if (SDL_GetTicks() - activated < 1000) { return; }
        shelf_click(962, 222);
        menu_at = SDL_GetTicks();
        break;
    case 10:
        if (!nested_menu(renderer, 222, &menu_at)) { return; }
        shelf_click(reopen_saved || close_draft ? 755 : 855, 253);
        break;
    case 11:
        if (reopen_saved || close_draft)
        {
            if (pixel(renderer, 300, 392) != 0x6ba3be ||
                pixel(renderer, 274, 418) != 0xfff3cf) { return; }
            SDL_SetClipboardText("");
            phase = 24;
            break;
        }
        if (!prompt) { return; }
        submit_path("/BrushFrame.as2", 1);
        break;
    case 12:
        if (prompt || !receipt(renderer) || receipt(renderer) == artwork_notice) { return; }
        artwork_notice = receipt(renderer);
        shelf_click(962, 60);
        menu_at = SDL_GetTicks();
        break;
    case 13:
        if (!nested_menu(renderer, 62, &menu_at)) { return; }
        shelf_click(795, 62);
        break;
    case 14:
        if (!receipt(renderer) || receipt(renderer) == artwork_notice) { return; }
        shelf_click(962, 60);
        menu_at = SDL_GetTicks();
        break;
    case 15:
        if (!nested_menu(renderer, 62, &menu_at)) { return; }
        shelf_click(795, 94);
        break;
    case 16:
        if (pixel(renderer, 300, 145) != 0xe04444) { return; }
        shelf_click(962, 60);
        menu_at = SDL_GetTicks();
        break;
    case 17:
        if (!nested_menu(renderer, 62, &menu_at)) { return; }
        shelf_click(870, 62);
        break;
    case 18:
        if (!prompt) { return; }
        submit_path("/Saved.svg", 1);
        break;
    case 19:
        if (prompt || access("Saved.svg", F_OK) != 0) { return; }
        puts("PASS nested brush and frame script saved");
        SDL_RemoveTimer(wake_timer);
        close_native_window(renderer);
        phase = 40;
        break;
    case 20:
        if (!nested_ink(renderer, ink_x, edit_y)) { return; }
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 21:
        if (pixel(renderer, ink_x, edit_y) != 0xffffff) { return; }
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        break;
    case 22:
        if (!nested_ink(renderer, ink_x, edit_y)) { return; }
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 23:
        if (pixel(renderer, ink_x, edit_y) != 0xffffff || !nested_ink(renderer, ink_x, ink_y)) { return; }
        puts("PASS new artwork in the reopened clip supported Undo and Redo");
        shelf_click(962, 60);
        menu_at = SDL_GetTicks();
        phase = 7; /* EN/RU: Close the artwork pane / закрыть окно графики. */
        break;
    case 25:
    {
        char *source = SDL_GetClipboardText();
        const int matched = source && !strcmp(source, "trace(\"NESTED_BRUSH\");");
        SDL_free(source);
        if (!matched)
        {
            if (SDL_GetTicks() - copied_at >= 750)
            {
                click(340, 418);
                select_all();
                chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
                copied_at = SDL_GetTicks();
            }
            return;
        }
        if (close_draft)
        {
            type_text("trace(\"CLOSE DRAFT\");");
            SDL_SetClipboardText("");
            select_all();
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            phase = 31;
            break;
        }
        puts("PASS reopened Pulse frame contained the exact AS2 script");
        shelf_click(962, 94);
        menu_at = SDL_GetTicks();
        activated = SDL_GetTicks();
        break;
    }
    case 26:
        if (SDL_GetTicks() - activated < 1000) { return; }
        shelf_click(962, 60);
        menu_at = SDL_GetTicks();
        break;
    case 27:
        if (!nested_menu(renderer, 62, &menu_at)) { return; }
        shelf_click(795, 94);
        break;
    case 28:
        if (pixel(renderer, 300, 145) != 0xe04444) { return; }
        shelf_click(962, 94);
        menu_at = SDL_GetTicks();
        break;
    case 29:
        if (!nested_menu(renderer, 94, &menu_at)) { return; }
        SDL_SetClipboardText("");
        shelf_click(795, 94);
        break;
    case 30:
    {
        const Uint32 now = SDL_GetTicks();
        char *output = SDL_GetClipboardText();
        const int matched = output && strstr(output, "NESTED_BRUSH\n");
        SDL_free(output);
        if (!matched)
        {
            if (now - copied_at >= 200 && copy_movie_output(renderer))
            {
                copied_at = now;
            }
            return;
        }
        puts("PASS Test Movie ran the restored nested frame script");
        SDL_RemoveTimer(wake_timer);
        close_native_window(renderer);
        phase = 40;
        break;
    }
    case 32:
    {
        char *source = SDL_GetClipboardText();
        const int matched = source && !strcmp(source, "trace(\"CLOSE DRAFT\");");
        SDL_free(source);
        if (!matched) { return; }
        shelf_click(36, 395);
        activated = SDL_GetTicks();
        break;
    }
    case 33:
        ink_y = 286;
        if (pixel(renderer, 685, 174) != 0x6ba3be ||
            pixel(renderer, ink_x, ink_y) != 0xffffff || SDL_GetTicks() - activated < 1000) { return; }
        drag(600, 670, ink_y);
        break;
    case 34:
        if (!nested_ink(renderer, ink_x, ink_y)) { return; }
        close_native_window(renderer);
        break;
    case 35:
        if (!confirm) { return; }
        click(775, 119);
        break;
    case 36:
        if (confirm || !nested_ink(renderer, ink_x, ink_y)) { return; }
        shelf_click(36, 463);
        SDL_SetClipboardText("");
        copied_at = SDL_GetTicks();
        break;
    case 37:
    {
        char *source = SDL_GetClipboardText();
        const int matched = source && !strcmp(source, "trace(\"CLOSE DRAFT\");");
        SDL_free(source);
        if (!matched)
        {
            if (pixel(renderer, 274, 418) == 0xfff3cf && SDL_GetTicks() - copied_at >= 750)
            {
                click(340, 418);
                select_all();
                chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
                copied_at = SDL_GetTicks();
            }
            return;
        }
        puts("PASS Cancel kept the pending nested brush and edited AS2");
        chord(SDLK_F12, SDL_SCANCODE_F12, KMOD_NONE);
        close_native_window(renderer);
        break;
    }
    case 38:
        if (!confirm) { return; }
        SDL_RemoveTimer(wake_timer);
        click(630, 119);
        phase = 40;
        break;
    default:
        return;
    }
    fprintf(stdout, "nested brush phase %d\n", current);
    fflush(stdout);
    ++phase;
}

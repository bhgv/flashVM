/* Copyright (c) 2026 bhgv
 * EN: Inspect and change a stopped caller's objects through the installed Movie Watch.
 * RU: Смотреть и менять объекты остановленного вызывающего кадра в установленном Movie Watch.
 */


/* EN: Ask the focused Watch to replace the clipboard with its current visible graph text.
 * RU: Попросить активный Watch записать текущий текст графа в буфер обмена. */
static void copy_watch_graph(void)
{
    SDL_SetClipboardText("");
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Verify exact clipboard contents for a scalar, including its original encoded bytes.
 * RU: Сверить точное содержимое буфера для скаляра, включая исходные байты. */
static int copied_scalar(const char *expected)
{
    char *text = SDL_GetClipboardText();
    const int matched = text && !strcmp(text, expected);
    SDL_free(text);
    return matched;
}


/* EN: Apply a scalar draft in the focused editor rather than overwriting the guest directly.
 * RU: Применить черновик в активном поле вместо прямой записи в гостя. */
static void edit_watch_scalar(const char *draft)
{
    select_all();
    type_text(draft);
    chord(SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
}


#include "paired-sdl-as3-watch-containers.inc"

/* EN: Drive each native UI transition after the previous visible state or clipboard reply.
 * RU: Отправлять события после подтверждения видимого состояния либо ответа из буфера. */
static void advance_watch_step(SDL_Renderer *renderer)
{
    static int phase;                /* EN/RU: Last sent transition / последний отправленный переход. */
    static unsigned before_step;     /* EN/RU: Previous retained stop / предыдущая остановка. */
    static unsigned pages;           /* EN/RU: Requested array pages / запрошенные страницы массива. */
    static unsigned row_moves;       /* EN/RU: Search moves within this caller / поиск строки в кадре. */
    static int formula_added;        /* EN/RU: Optional expression already submitted / формула уже отправлена. */
    static int formula_card_added;   /* EN/RU: Visible expression submitted / выражение карточки отправлено. */
    const unsigned stop = phase > 0 ? movie_stop_stamp(renderer) : 0;
    const char *next = NULL;
    switch (phase)
    {
    case 0:
        if (pixel(renderer, 267, 40) != 0xfff3cf)
        {
            return;
        }
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        next = "launch Debug Movie";
        break;
    case 1:
    {
        const char *line = getenv("FVM_REPLAY_BREAK_LINE");
        if (!stop || pixel(renderer, 520, 495) != 0x30445b || !line)
        {
            return;
        }
        before_step = stop;
        click(510, 494);
        select_all();
        type_text(line);
        chord(SDLK_F9, SDL_SCANCODE_F9, KMOD_NONE);
        next = "set the callee breakpoint";
        break;
    }
    case 2:
        if (pixel(renderer, 700, 495) != 0x335144)
        {
            return;
        }
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        next = "continue to the first guest frame";
        break;
    case 3:
        if (pixel(renderer, 227, 140) != 0x24b892)
        {
            return;
        }
        click(227, 140);
        next = "click the guest to enter the nested call";
        break;
    case 4:
        if (!stop || stop == before_step || pixel(renderer, 645, 470) != 0x243b52)
        {
            return;
        }
        if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
        {
            click(884, 55);
        }
        else
        {
            chord(SDLK_F12, SDL_SCANCODE_F12, KMOD_CTRL);
        }
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_CTRL);
        copy_watch_graph();
        next = "raise Watch and select the caller";
        break;
    case 5:
        if (!copied_watch("Watch   #1") || !copied_watch("samples  [+]"))
        {
            return;
        }
        if (!copied_watch("> samples  [+]"))
        {
            if (++row_moves > 6)
            {
                fputs("Watch caller's sample array was not selectable\n", stderr);
                exit(2);
            }
            chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
            copy_watch_graph();
            return;
        }
        chord(SDLK_RIGHT, SDL_SCANCODE_RIGHT, KMOD_NONE);
        copy_watch_graph();
        next = "expand samples";
        break;
    case 6:
        if (!copied_watch("> [0]  1000"))
        {
            return;
        }
        if (copied_watch("[47]  1047"))
        {
            fputs("Watch fixture did not require a page\n", stderr);
            exit(2);
        }
        puts("PASS AS3 Watch expanded the caller's captured array");
        chord(SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
        copy_watch_graph();
        next = "load first additional array page";
        break;
    case 7:
        if (!copied_watch("> [0]  1000"))
        {
            return;
        }
        if (!copied_watch("[47]  1047"))
        {
            if (copied_watch("Reading fields"))
            {
                copy_watch_graph();
                return;
            }
            if (!copied_watch("Page Down reads more") || ++pages > 6)
            {
                char *clipboard = SDL_GetClipboardText();
                fprintf(stderr, "Watch did not copy the final array field\n%s\n", clipboard ? clipboard : "");
                SDL_free(clipboard);
                exit(2);
            }
            chord(SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
            copy_watch_graph();
            return;
        }
        if (getenv("FVM_REPLAY_WATCH_FORMULA") != NULL && !copied_watch("= samples[47] + 1 = 1048"))
        {
            if (formula_added)
            {
                fputs("Watch did not evaluate the paged array expression\n", stderr);
                exit(2);
            }
            formula_added = 1;
            SDL_SetClipboardText("samples[47] + 1");
            chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return;
        }
        puts("PASS AS3 Watch loaded additional fields from the stopped guest");
        chord(SDLK_F2, SDL_SCANCODE_F2, KMOD_NONE);
        next = "open the scalar editor";
        break;
    case 8:
        if (pixel(renderer, 700, 495) != 0x395769)
        {
            return;
        }
        edit_watch_scalar("no");
        next = "submit a refused scalar value";
        break;
    case 9:
        if (pixel(renderer, 700, 495) != 0x623b36)
        {
            return;
        }
        before_step = stop;
        edit_watch_scalar("9090");
        next = "replace [0] and wait for a new snapshot";
        break;
    case 10:
        if (!stop || stop == before_step || pixel(renderer, 700, 495) == 0x623b36)
        {
            return;
        }
        copy_watch_graph();
        next = "read the array after the edit";
        break;
    case 11:
        if (!copied_watch("> [0]  9090"))
        {
            return;
        }
        puts("PASS AS3 Watch replaced a stopped array value and read it from the fresh VM snapshot");
        chord(SDLK_3, SDL_SCANCODE_3, KMOD_CTRL);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL | KMOD_SHIFT);
        next = "copy [0] in binary";
        break;
    case 12:
        if (!copied_scalar("0b10001110000010"))
        {
            return;
        }
        puts("PASS AS3 copied the edited SWF value in binary");
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        chord(SDLK_5, SDL_SCANCODE_5, KMOD_CTRL);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL | KMOD_SHIFT);
        next = "copy [1] as hexadecimal bytes";
        break;
    case 13:
        if (!copied_scalar("0xc3a9"))
        {
            return;
        }
        chord(SDLK_4, SDL_SCANCODE_4, KMOD_CTRL);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL | KMOD_SHIFT);
        next = "copy [1] in Latin-1";
        break;
    case 14:
        if (!copied_scalar("\xc3\x83\xc2\xa9"))
        {
            return;
        }
        puts("PASS AS3 copied the exact bytes and Latin-1 view of a SWF string");
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        chord(SDLK_RIGHT, SDL_SCANCODE_RIGHT, KMOD_NONE);
        copy_watch_graph();
        next = "expand the object at samples[2]";
        break;
    case 15:
        if (!copied_watch("[2]   object") || !copied_watch("> count  41"))
        {
            return;
        }
        puts("PASS AS3 Watch opened the nested object in the caller's array");
        before_step = stop;
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_SHIFT);
        next = "step over the property assignment";
        break;
    case 16:
        if (!stop || stop == before_step)
        {
            return;
        }
        copy_watch_graph();
        next = "read the already-expanded object from the new stop";
        break;
    case 17:
        if (!copied_watch("[2]   object") || !copied_watch("> count  42"))
        {
            return;
        }
        puts("PASS AS3 Watch kept the caller and refreshed the expanded object after Step Over");
        chord(SDLK_LEFT, SDL_SCANCODE_LEFT, KMOD_NONE);
        chord(SDLK_6, SDL_SCANCODE_6, KMOD_CTRL);
        chord(SDLK_LEFT, SDL_SCANCODE_LEFT, KMOD_NONE);
        chord(SDLK_6, SDL_SCANCODE_6, KMOD_CTRL);
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        copy_watch_graph();
        row_moves = 0;
        phase = 19;
        next = "pin the object in the array and the array itself";
        break;
    case 20:
        if (!copied_watch("Watch   #1"))
        {
            return;
        }
        if (!copied_watch("> alias  [+]"))
        {
            if (++row_moves > 6)
            {
                fputs("Watch canvas could not select the alias\n", stderr);
                exit(2);
            }
            chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
            copy_watch_graph();
            return;
        }
        chord(SDLK_6, SDL_SCANCODE_6, KMOD_CTRL);
        click(829, 211);
        copy_watch_graph();
        next = "show the named Watch cards";
        break;
    case 21:
        if (!copied_watch("samples ↔ alias") || !copied_watch("samples[2] → samples[2]"))
        {
            return;
        }
        click(514, 262);
        copy_watch_graph();
        next = "expand the object card";
        break;
    case 22:
        if (!formula_card_added && (!copied_watch("count = 42") || !copied_watch("self = ↻")))
        {
            return;
        }
        if (pixel(renderer, 490, 276) != 0xffe7d2 || pixel(renderer, 490, 290) == 0xffe7d2)
        {
            return;
        }
        if (!check_formula_before(renderer, &formula_card_added))
        {
            return;
        }
        puts("PASS AS3 Watch cards showed named aliases, an array reference and an expanded self cycle");
        puts("PASS AS3 Watch highlighted the changed field after Step Over");
        context_click(514, 273);
        next = "open the menu on the count field";
        break;
    case 23:
        if (pixel(renderer, 515, 274) != 0x293d53)
        {
            return;
        }
        SDL_SetClipboardText("");
        click(548, 343);
        next = "copy the exact array member path";
        break;
    case 24:
        if (!copied_scalar("samples[2].count"))
        {
            return;
        }
        context_click(514, 273);
        next = "open the format menu for the same field";
        break;
    case 25:
        if (pixel(renderer, 515, 274) != 0x293d53)
        {
            return;
        }
        click(548, 402);
        copy_watch_graph();
        next = "format count in hexadecimal";
        break;
    case 26:
        if (!copied_watch("count = 0x2a"))
        {
            return;
        }
        context_click(514, 273);
        next = "open the edit menu for the nested field";
        break;
    case 27:
        if (pixel(renderer, 515, 274) != 0x293d53)
        {
            return;
        }
        click(548, 322);
        next = "edit count without switching out of Watch";
        break;
    case 28:
        if (pixel(renderer, 700, 495) != 0x395769)
        {
            return;
        }
        before_step = stop;
        edit_watch_scalar("73");
        next = "submit count to the stopped caller's object";
        break;
    case 29:
        if (!stop || before_step == stop || pixel(renderer, 700, 495) == 0x395769)
        {
            return;
        }
        copy_watch_graph();
        next = "copy the expanded card after the confirmed write";
        break;
    case 30:
        if (!copied_watch("count = 0x49"))
        {
            return;
        }
        if (!check_formula_after(renderer))
        {
            return;
        }
        puts("PASS AS3 Watch copied, formatted and edited the clicked nested field in place");
        context_click(720, 373);
        phase = 47;
        next = "open the expression card's menu after recalculating it";
        break;
    case 48:
    case 49:
    case 50:
    case 51:
        next = advance_formula_menu(renderer, phase);
        if (!next)
        {
            return;
        }
        break;
    case 52:
        next = advance_watch_navigation(renderer);
        if (!next)
        {
            return;
        }
        phase = 30;
        break;
    case 31:
        if (pixel(renderer, 515, 274) != 0x293d53)
        {
            return;
        }
        click(548, 282);
        copy_watch_graph();
        next = "pin the named field as its own card";
        break;
    case 32:
        if (!copied_watch("[samples[2].count]"))
        {
            return;
        }
        context_click(514, 273);
        next = "open the menu for the already pinned field";
        break;
    case 33:
        if (pixel(renderer, 515, 274) != 0x293d53)
        {
            return;
        }
        click(548, 282);
        copy_watch_graph();
        next = "remove the pin directly from the clicked field";
        break;
    case 34:
        if (!copied_watch("[samples[2]]") || copied_watch("[samples[2].count]"))
        {
            return;
        }
        puts("PASS AS3 Watch pinned and removed the exact field directly from its card");
        click(715, 262);
        copy_watch_graph();
        next = "expand the array card before scrolling";
        break;
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
    case 47:
        next = advance_watch_containers(renderer, phase, stop);
        if (!next)
        {
            return;
        }
        if (phase == 47)
        {
            phase = 17;
        }
        break;
    case 18:
        if (pixel(renderer, 227, 140) != 0xc85825)
        {
            return;
        }
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        next = "close the resumed movie";
        break;
    case 19:
        if (pixel(renderer, 267, 40) != 0xfff3cf || pixel(renderer, 227, 140) == 0xc85825)
        {
            return;
        }
        puts("PASS AS3 resumed and closed the stepped movie");
        close_native_window(renderer);
        next = "close the desktop";
        break;
    default:
        return;
    }
    fprintf(stderr, "AS3 Watch replay %d: %s\n", phase, next);
    fflush(stdout);
    ++phase;
}

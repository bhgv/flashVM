/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 declaration dock through real SDL with Dis paused.
 * RU: Проверить полку объявлений AS3 через SDL при остановленной Dis.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


/* EN: Notify the runner after a visible transition, retaining no file handle.
 * RU: Сообщить сценарию о видимом переходе без сохранения файлового дескриптора. */
static void gate(const char *name)
{
    FILE *marker = fopen(name, "w");
    if (!marker || fclose(marker))
    {
        exit(2);
    }
}


/* EN: Use the normal native copy shortcut to verify the current source selection.
 * RU: Сверить выделение исходника обычной нативной командой копирования. */
static int selected_word(const char *expected)
{
    char *bytes = SDL_GetClipboardText();
    int exact = bytes && !strcmp(bytes, expected);
    SDL_free(bytes);
    if (!exact)
    {
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    return exact;
}


/* EN: Select the first visible result without relying on glyph metrics.
 * RU: Выбрать первую строку списка независимо от метрик шрифта. */
static void pick(void)
{
    SDL_SetClipboardText("");
    click(184, 115);
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Replace only the outline query, leaving the source text untouched.
 * RU: Заменить только фильтр полки, сохранив текст исходника. */
static void filter(const char *query)
{
    click(169, 66);
    select_all();
    type_text(query);
}


/* EN: Turn the first page after Dis has acknowledged the pause.
 * RU: Перелистнуть первую страницу после подтверждения остановки Dis. */
static Uint32 SDLCALL next_page(Uint32 delay, void *unused)
{
    (void)unused;
    if (access("dis-paused", F_OK))
    {
        return delay;
    }
    click(246, 218);
    return 0;
}


/* EN: Close through SDL after Dis resumes. The final unchanged view may not redraw.
 * RU: Закрыть через SDL после возобновления Dis. Последний снимок может не перерисоваться. */
static Uint32 SDLCALL finish_outline(Uint32 delay, void *pending)
{
    if (access("dis-resumed", F_OK))
    {
        return delay;
    }
    post(pending);
    return 0;
}


/* EN: Observe rendered rows and clipboard content before proceeding to each action.
 * RU: Дождаться отрисованных строк и содержимого буфера перед каждым действием. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase = -3;
    static SDL_Event close_event;
    const unsigned row = 0xf6f8fc;
    const unsigned panel = 0xdce5ee;
    const unsigned active = 0xaed4f2;
    const unsigned result = pixel(renderer, 251, 112);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    switch (phase)
    {
    case -3:
        if (result == row && source_visible(renderer, 300, 23))
        {
            phase++;
            click(178, 45);
        }
        break;
    case -2:
        if (result == row && pixel(renderer, 175, 40) == active && pixel(renderer, 125, 40) != active)
        {
            phase++;
            click(225, 45);
        }
        break;
    case -1:
        if (result == row && pixel(renderer, 225, 40) == active)
        {
            phase++;
            puts("PASS AS3 source shelf opened the installed API and extension catalogs");
            fflush(stdout);
            click(122, 45);
        }
        break;
    case 0:
        if (result == row && pixel(renderer, 125, 40) == active)
        {
            phase++;
            gate("table-ready");
            if (!SDL_AddTimer(20, next_page, NULL))
            {
                exit(2);
            }
        }
        break;
    case 1:
        if (result == row && pixel(renderer, 107, 215) == row)
        {
            phase += 2;
            pick();
        }
        break;
    case 3:
        if (selected_word("alpha03"))
        {
            phase++;
            click(203, 90);
        }
        break;
    case 4:
        if (result == row && pixel(renderer, 215, 100) == active)
        {
            phase++;
            pick();
        }
        break;
    case 5:
        if (selected_word("Outline"))
        {
            phase++;
            click(243, 90);
        }
        break;
    case 6:
        if (result == row && pixel(renderer, 252, 100) == active)
        {
            phase++;
            pick();
        }
        break;
    case 7:
        if (selected_word("rocket"))
        {
            phase++;
            click(159, 90);
            filter("CHOOSE");
        }
        break;
    case 8:
        if (result == row && pixel(renderer, 177, 100) == active &&
            pixel(renderer, 251, 134) != 0xe9eff5)
        {
            phase++;
            pick();
        }
        break;
    case 9:
        if (selected_word("Choose_71"))
        {
            phase++;
            type_text("Renamed");
        }
        break;
    case 10:
        if (result == panel)
        {
            phase++;
            filter("RENAMED");
        }
        break;
    case 11:
        if (result == row)
        {
            phase++;
            pick();
        }
        break;
    case 12:
        if (selected_word("Renamed"))
        {
            phase++;
            type_text("Choose_71");
            filter("Цель");
        }
        break;
    case 13:
        if (result == row)
        {
            phase++;
            pick();
        }
        break;
    case 14:
        /* EN: Exercise an empty draft, then restore it without involving Dis.
         * RU: Проверить пустой черновик и восстановить его без обращения к Dis. */
        if (selected_word("Цель"))
        {
            phase++;
            select_all();
            chord(SDLK_x, SDL_SCANCODE_X, KMOD_CTRL);
        }
        break;
    case 15:
        if (result == panel)
        {
            char *draft = SDL_GetClipboardText();
            int whole_draft = draft && strstr(draft, "rocket") && strstr(draft, "Цель");
            SDL_free(draft);
            if (!whole_draft)
            {
                fputs("Expected the full source draft on the clipboard after Cut\n", stderr);
                exit(2);
            }
            phase++;
            chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
        }
        break;
    case 16:
        if (result == row)
        {
            phase++;
            pick();
        }
        break;
    case 17:
        if (selected_word("Цель"))
        {
            phase++;
            click(255, 46);
        }
        break;
    case 18:
        if (pixel(renderer, 103, 45) != panel)
        {
            phase++;
            SDL_SetClipboardText("");
            click(961, 285);
            click(850, 479);
        }
        break;
    case 19:
        if (selected_word("Choose_71"))
        {
            phase++;
            SDL_SetClipboardText("");
            click(961, 285);
            click(850, 511);
        }
        break;
    case 20:
        if (selected_word("Цель"))
        {
            phase++;
            puts("PASS AS3 outline paged, filtered and followed the live draft with Dis paused");
            fflush(stdout);
            gate("table-shifted");
            close_event.type = SDL_WINDOWEVENT;
            close_event.window.event = SDL_WINDOWEVENT_CLOSE;
            close_event.window.windowID = SDL_GetWindowID(SDL_RenderGetWindow(renderer));
            if (!SDL_AddTimer(20, finish_outline, &close_event))
            {
                exit(2);
            }
        }
        break;
    }
    present(renderer);
}

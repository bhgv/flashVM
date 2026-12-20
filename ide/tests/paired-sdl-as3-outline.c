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
    click(380, 115);
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Replace only the outline query, leaving the source text untouched.
 * RU: Заменить только фильтр полки, сохранив текст исходника. */
static void filter(const char *query)
{
    click(365, 66);
    select_all();
    type_text(query);
}


/* EN: Open the outline from the Symbols shelf once Dis has acknowledged the pause.
 * RU: Открыть структуру из полки «Имена» после подтверждения остановки Dis. */
static Uint32 SDLCALL open_outline(Uint32 delay, void *unused)
{
    (void)unused;
    if (access("dis-paused", F_OK))
    {
        return delay;
    }
    click(961, 285);
    click(772, 543);
    return 0;
}


/* EN: Observe rendered rows and clipboard content before proceeding to each action.
 * RU: Дождаться отрисованных строк и содержимого буфера перед каждым действием. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    const unsigned row = 0xf6f8fc;
    const unsigned panel = 0xdce5ee;
    const unsigned active = 0xaed4f2;
    const unsigned result = pixel(renderer, 447, 112);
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
    case 0:
        if (source_visible(renderer, 120, 23))
        {
            phase++;
            gate("table-ready");
            if (!SDL_AddTimer(20, open_outline, NULL))
            {
                exit(2);
            }
        }
        break;
    case 1:
        if (result == row && pixel(renderer, 440, 215) == row)
        {
            phase++;
            click(442, 218);
        }
        break;
    case 2:
        if (result == row && pixel(renderer, 310, 215) == row)
        {
            phase++;
            pick();
        }
        break;
    case 3:
        if (selected_word("alpha03"))
        {
            phase++;
            click(399, 90);
        }
        break;
    case 4:
        if (result == row && pixel(renderer, 411, 100) == active)
        {
            phase++;
            pick();
        }
        break;
    case 5:
        if (selected_word("Outline"))
        {
            phase++;
            click(439, 90);
        }
        break;
    case 6:
        if (result == row && pixel(renderer, 448, 100) == active)
        {
            phase++;
            pick();
        }
        break;
    case 7:
        if (selected_word("rocket"))
        {
            phase++;
            click(355, 90);
            filter("CHOOSE");
        }
        break;
    case 8:
        if (result == row && pixel(renderer, 373, 100) == active &&
            pixel(renderer, 447, 134) != 0xe9eff5)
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
        if (selected_word("Цель"))
        {
            phase++;
            click(449, 46);
        }
        break;
    case 15:
        if (pixel(renderer, 299, 45) != panel)
        {
            phase++;
            SDL_SetClipboardText("");
            click(961, 285);
            click(772, 479);
        }
        break;
    case 16:
        if (selected_word("Choose_71"))
        {
            phase++;
            SDL_SetClipboardText("");
            click(961, 285);
            click(772, 511);
        }
        break;
    case 17:
        if (selected_word("Цель"))
        {
            phase++;
            puts("PASS AS3 outline paged, filtered and followed the live draft with Dis paused");
            fflush(stdout);
            gate("table-shifted");
        }
        break;
    case 18:
        if (access("dis-resumed", F_OK) == 0)
        {
            phase++;
            close_native_window(renderer);
        }
        break;
    }
    present(renderer);
}

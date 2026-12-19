/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 startup card and verify the saved document after a restart.
 * RU: Проверить стартовую карточку AS3 и сохранённый документ после перезапуска.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>



/* EN: Sample the borrowed renderer and advance one startup or recent-file action.
 * RU: Проверить переданный рендерер и выполнить один шаг запуска или открытия недавнего файла. */
static void advance(SDL_Renderer *renderer)
{
    static int step; /* Ordered replay state on the SDL owner thread. */
    const char *expected = getenv("FVM_AS3_RECENT_CONTENTS");
    const int card = pixel(renderer, 625, 519) == 0x293d53;
    const int modal = pixel(renderer, 660, 283) == 0x293d53;
    int x, y;
    switch (step)
    {
    case 0:
        if (!card || pixel(renderer, 13, 61) != 0x30445b)
        {
            return;
        }
        if (expected)
        {
            if (pixel(renderer, 345, 335) != 0x30445b)
            {
                return;
            }
            click(378, 343);
        }
        else
        {
            if (pixel(renderer, 345, 335) == 0x30445b)
            {
                fputs("Empty recent slot is interactive\n", stderr);
                exit(2);
            }
            click(368, 206);
        }
        break;
    case 1:
        if (expected)
        {
            if (card || !title(renderer, 0x4b657d, &x, &y) ||
                !source_visible(renderer, x, y))
            {
                return;
            }
            click(x + 24, y + 34);
            SDL_SetClipboardText("before recent copy");
            select_all();
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        }
        else
        {
            if (!modal)
            {
                return;
            }
            chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        }
        break;
    case 2:
        if (expected)
        {
            char *text = SDL_GetClipboardText();
            const int copied = text && strcmp(text, expected) == 0;
            SDL_free(text);
            if (!copied)
            {
                return;
            }
            puts("PASS AS3 reopened the saved recent source after restart");
            click(25, 61);
            step = 3;
        }
        else
        {
            if (modal || !card)
            {
                return;
            }
            click(612, 165);
        }
        break;
    case 3:
        if (card)
        {
            return;
        }
        puts("PASS AS3 startup dialog cancelled and welcome card dismissed");
        click(25, 61);
        break;
    case 4:
        if (pixel(renderer, 85, 187) != 0x30445b)
        {
            return;
        }
        click(112, 187);
        break;
    default:
        return;
    }
    ++step;
}



/* EN: Read a packaged lesson in both languages through the real clipboard control.
 * RU: Прочитать урок пакета на обоих языках через настоящий буфер обмена. */
static void tutorial(SDL_Renderer *renderer)
{
    static int step; /* Ordered replay state on the SDL owner thread. */
    const int panel = pixel(renderer, 782, 106) == 0x293d53;
    const unsigned int row = pixel(renderer, 190, 185);
    const int choice = row == 0x30445b || row == 0x405e78;
    const int back = pixel(renderer, 190, 142) == 0x30445b;
    const int lesson = pixel(renderer, 714, 491) == 0x30445b;
    const int reopening = getenv("FVM_AS3_REOPEN_TUTORIAL") != NULL;
    char *text;
    int matched;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 625, 519) != 0x293d53)
        {
            return;
        }
        click(500, 277);
        break;
    case 1:
        if (!panel || !choice || back)
        {
            return;
        }
        click(220, 193);
        break;
    case 2:
        if (!back || !choice)
        {
            return;
        }
        click(220, 193);
        break;
    case 3:
        if (!lesson || choice || pixel(renderer, 189, 179) != 0x1b3159)
        {
            return;
        }
        SDL_SetClipboardText("before tutorial copy");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 4:
    case 6:
        text = SDL_GetClipboardText();
        matched = text && strstr(text, step == 4 && !reopening ? "Start with an empty drawing and one visible layer."
                                               : "Начните с чистого листа и одного видимого слоя.");
        SDL_free(text);
        if (!matched)
        {
            return;
        }
        if (step == 4 && !reopening)
        {
            click(744, 151);
        }
        else
        {
            puts(reopening ? "PASS AS3 restored the tutorial language after restart"
                           : "PASS AS3 read the installed tutorial in English and Russian");
            chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
            step = 6;
        }
        break;
    case 5:
        if (pixel(renderer, 729, 142) != 0x336d73)
        {
            return;
        }
        SDL_SetClipboardText("before translation copy");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 7:
        if (panel)
        {
            return;
        }
        click(25, 61);
        break;
    case 8:
        if (pixel(renderer, 85, 187) != 0x30445b)
        {
            return;
        }
        click(112, 187);
        break;
    default:
        return;
    }
    ++step;
}


/* EN: Observe the borrowed renderer on its owner thread before the real SDL presentation.
 * RU: Проверить переданный рендерер на потоке владельца перед штатным показом SDL. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *); /* Next renderer in the loader chain. */
    if (!present_real)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (!present_real)
        {
            exit(2);
        }
    }
    if (getenv("FVM_AS3_TUTORIAL"))
    {
        tutorial(renderer);
    }
    else
    {
        advance(renderer);
    }
    present_real(renderer);
}

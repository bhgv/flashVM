/* Copyright (c) 2026 bhgv
 * EN: Drive AS3 help search and packaged examples through real SDL.
 * RU: Проверить поиск справки AS3 и примеры из пакета через SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Post a secondary click over the selected API catalog row.
 * RU: Отправить щелчок ПКМ по строке каталога API. */
static void secondary(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_RIGHT;
    event.button.state = SDL_PRESSED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.state = SDL_RELEASED;
    post(&event);
}


/* EN: Check the real SDL clipboard after a Ctrl+C in the Output window.
 * RU: Проверить системный буфер SDL после Ctrl+C в окне вывода. */
static int copied(const char *line)
{
    char *value = SDL_GetClipboardText();
    int got = value && strstr(value, line);
    SDL_free(value);
    return got;
}


/* EN: Search in the chosen language and wait for trace from the packaged guest.
 * RU: Найти статью на нужном языке и дождаться trace из гостевого фильма. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static const char *queries[] = {
        "original order in place", "байтов UTF-8 без",
        "Starts a solid fill", "flash.utils.Timer.start"
    };
    static const char *expected[] = {
        "Array.sort: 20,10,3", "ByteArray: IDE", "Graphics: rectangle 80", "Timer: 1"
    };
    static int choose, phase, reported;
    static void (SDLCALL *present)(SDL_Renderer *);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        const char *entry = getenv("FVM_HELP_EXAMPLE");
        if (!present || !entry || strlen(entry) != 1 || entry[0] < '0' || entry[0] > '3')
        {
            exit(2);
        }
        choose = entry[0] - '0';
    }
    if (phase == 0 && pixel(renderer, 251, 112) == 0xf6f8fc)
    {
        ++phase;
        click(178, 45);
    }
    else if (phase == 1 && pixel(renderer, 175, 40) == 0xaed4f2 && pixel(renderer, 251, 112) == 0xf6f8fc)
    {
        ++phase;
        click(158, 66);
        type_text("Array.sort");
    }
    else if (phase == 2 && pixel(renderer, 251, 130) == 0xe9eff5 &&
             pixel(renderer, 251, 166) != 0xe9eff5)
    {
        ++phase;
        secondary(146, 128);
    }
    else if (phase == 3 && pixel(renderer, 149, 129) == 0x293d53)
    {
        ++phase;
        click(170, 143);
    }
    else if (phase == 4 && pixel(renderer, 183, 125) == 0xffffff)
    {
        ++phase;
        click(310, 152);
    }
    else if (phase == 5 && pixel(renderer, 200, 190) == 0xffffff &&
             pixel(renderer, 690, 183) == 0xf6f9fc)
    {
        ++phase;
        if (choose == 1)
        {
            click(750, 150);
        }
        click(253, 189);
        type_text(queries[choose]);
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
    }
    else if (phase == 6 && pixel(renderer, 713, 220) == 0xf6f9fc)
    {
        ++phase;
        click(232, 224);
    }
    else if (phase == 7 && pixel(renderer, 525, 144) == 0xf6f9fc)
    {
        ++phase;
        click(470, 153);
    }
    else if (phase == 8 && pixel(renderer, 800, 542) == 0xf2f3f1)
    {
        ++phase;
        click(800, 542);
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 9)
    {
        if (copied(expected[choose]))
        {
            ++phase;
            printf("PASS AS3 searched and ran %s\n", expected[choose]);
            fflush(stdout);
            close_native_window(renderer);
        }
        else
        {
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        }
    }
    if (phase != reported)
    {
        reported = phase;
        fprintf(stderr, "AS3 help replay step %d\n", phase);
    }
    present(renderer);
}

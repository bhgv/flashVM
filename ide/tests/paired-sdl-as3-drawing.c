/* Copyright (c) 2026 bhgv
 * EN: Drive color controls and the wide drawing dock through native input.
 * RU: Проверить цвета и широкий инспектор рисования штатным вводом.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Click only after the previous visible response reaches the renderer.
 * RU: Щёлкнуть после появления результата предыдущей команды. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    if (phase == 0 && pixel(renderer, 240, 138) == 0xe18437)
    {
        phase++;
        click(451, 45);
    }
    else if (phase == 1 && pixel(renderer, 240, 84) == 0xf3f6fa)
    {
        phase++;
        click(359, 94);
    }
    else if (phase == 2 && pixel(renderer, 458, 44) == 0xe04444 &&
        pixel(renderer, 456, 62) == 0x245ac4)
    {
        phase++;
        click(451, 65);
    }
    else if (phase == 3 && pixel(renderer, 240, 84) == 0xf3f6fa)
    {
        phase++;
        click(415, 94);
    }
    else if (phase == 4 && pixel(renderer, 456, 62) == 0x229955 &&
        pixel(renderer, 458, 44) == 0xe04444)
    {
        puts("PASS independent fill and stroke controls");
        fflush(stdout);
        phase++;
        click(458, 18);
    }
    else if (phase == 5 && pixel(renderer, 750, 440) == 0xf1f4f8)
    {
        puts("PASS wide drawing dock and compact color controls");
        fflush(stdout);
        phase++;
        close_native_window(renderer);
    }
    else if (phase == 6 && pixel(renderer, 870, 52) == 0x293d53)
    {
        phase++;
        click(630, 119);
    }
    present(renderer);
}

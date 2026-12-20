/* Copyright (c) 2026 bhgv
 * EN: Place a library bitmap through the installed AS3 scene panel.
 * RU: Разместить растр библиотеки через панель сцены установленной IDE AS3.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


/* EN: Wait for the accepted scene display, then send one command per step.
 * RU: Дождаться подтверждённого снимка сцены, затем послать команду шага. */
static void advance(SDL_Renderer *renderer)
{
    static int phase; /* EN/RU: Last transition / последний переход. */
    if (phase == 0 && pixel(renderer, 226, 144) == 0xe04444 && pixel(renderer, 555, 51) == 0xffcb71)
    {
        click(712, 43);
    }
    else if (phase == 1 && pixel(renderer, 740, 51) == 0xffcb71)
    {
        click(636, 89);
    }
    else if (phase == 2 && pixel(renderer, 197, 115) == 0x202020)
    {
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    }
    else if (phase == 3 && pixel(renderer, 197, 115) == 0xf0f0f0)
    {
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
    }
    else if (phase == 4 && pixel(renderer, 197, 115) == 0x202020)
    {
        click(965, 253);
    }
    else if (phase == 5 && pixel(renderer, 938, 253) == 0x252b2e)
    {
        click(779, 253);
    }
    else if (phase == 6 && pixel(renderer, 938, 253) != 0x252b2e && pixel(renderer, 488, 456) == 0xbfd9e8)
    {
        click(965, 253);
    }
    else if (phase == 7 && pixel(renderer, 938, 253) == 0x252b2e)
    {
        click(896, 253);
    }
    else if (phase == 8 && pixel(renderer, 860, 260) == 0x252b2e)
    {
        click(890, 253);
    }
    else if (phase == 9 && pixel(renderer, 197, 490) == 0x202020)
    {
        click(965, 61);
    }
    else if (phase == 10 && pixel(renderer, 938, 61) == 0x252b2e)
    {
        click(850, 61);
    }
    else if (phase == 11 && pixel(renderer, 431, 8) == 0x28554a)
    {
        click(965, 61);
    }
    else if (phase == 12 && pixel(renderer, 938, 61) == 0x252b2e)
    {
        click(850, 93);
    }
    else if (phase == 13 && pixel(renderer, 226, 144) == 0xe04444)
    {
        click(967, 20);
    }
    else if (phase == 14 && pixel(renderer, 765, 257) == 0x252b2e)
    {
        click(847, 84);
    }
    else if (phase == 15 && pixel(renderer, 660, 283) == 0x293d53)
    {
        submit_path("/Placed.svg", 1);
    }
    else if (phase == 16 && pixel(renderer, 660, 283) != 0x293d53 && access("Placed.svg", F_OK) == 0)
    {
        puts("PASS AS3 placed a library bitmap and replayed its history");
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 library phase %d\n", phase);
    ++phase;
}

/* EN: Observe the borrowed SDL renderer on its thread, then present once.
 * RU: Проверить кадр на потоке SDL и передать его на показ один раз. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *); /* EN/RU: SDL entry point / функция SDL. */
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    advance(renderer);
    present(renderer);
}

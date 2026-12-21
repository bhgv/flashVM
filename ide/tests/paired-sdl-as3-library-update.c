/* Copyright (c) 2026 bhgv
 * EN: Drive AS3 MovieClip library replacement and history through the native SDL input path.
 * RU: Проверить замену рисунка MovieClip и историю AS3 через штатный ввод SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


/* EN: Wait for the displayed source and both history transitions before saving.
 * RU: Дождаться показанного рисунка и обоих переходов истории перед сохранением. */
static void advance(SDL_Renderer *renderer)
{
    static int phase; /* EN/RU: Last replay transition / последний шаг сценария. */
    const unsigned int art = pixel(renderer, 197, 115);
    const int prompt = pixel(renderer, 660, 283) == 0x293d53;
    if (phase == 0 && art == 0x229955 && pixel(renderer, 555, 51) == 0xffcb71)
    {
        click(712, 43);
    }
    else if (phase == 1 && art == 0x229955 && pixel(renderer, 740, 51) == 0xffcb71)
    {
        click(800, 67);
    }
    else if (phase == 2 && art == 0x2040c0 && pixel(renderer, 431, 8) == 0x28554a)
    {
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    }
    else if (phase == 3 && art == 0x229955)
    {
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
    }
    else if (phase == 4 && art == 0x2040c0)
    {
        click(967, 20);
    }
    else if (phase == 5 && pixel(renderer, 765, 257) == 0x252b2e)
    {
        click(847, 84);
    }
    else if (phase == 6 && prompt)
    {
        submit_path("/Updated.svg", 1);
    }
    else if (phase == 7 && !prompt && access("Updated.svg", F_OK) == 0)
    {
        puts("PASS AS3 updated a shared MovieClip, undid and redid the replacement");
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 library update phase %d\n", phase);
    ++phase;
}


/* EN: Observe the borrowed renderer on the SDL owner before each present.
 * RU: Проверить заимствованный отрисовщик на потоке SDL перед показом. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *); /* EN/RU: Real SDL function / штатная функция SDL. */
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    advance(renderer);
    present(renderer);
}

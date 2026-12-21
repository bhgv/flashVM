/* Copyright (c) 2026 bhgv
 * EN: Drive AS3 MovieClip deletion and history through the native SDL input path.
 * RU: Проверить удаление MovieClip и историю AS3 через штатный ввод SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


/* EN: Advance after each observable dialog or artwork transition.
 * RU: Продолжить после видимого перехода диалога или рисунка. */
static void advance(SDL_Renderer *renderer)
{
    static int phase; /* EN/RU: Last replay transition / последний шаг сценария. */
    int width, height;
    if (SDL_GetRendererOutputSize(renderer, &width, &height) != 0)
    {
        return;
    }
    const int left = (width - 540) / 2;
    const int top = (height - 314) / 2;
    const int dialog = pixel(renderer, left + 2, top + 2) == 0x293d53;
    const unsigned int art = pixel(renderer, 197, 115);
    const int button_y = top + 291;
    switch (phase)
    {
    case 0:
        if (art != 0x229955 || pixel(renderer, 555, 51) != 0xffcb71)
        {
            return;
        }
        click(712, 43);
        break;
    case 1:
    case 5:
        if (dialog || art != 0x229955 || pixel(renderer, 740, 51) != 0xffcb71)
        {
            return;
        }
        click(858, 67);
        break;
    case 2:
        if (!dialog || pixel(renderer, left + 80, button_y) == 0x293d53)
        {
            return;
        }
        click(left + 103, button_y);
        break;
    case 3:
        if (!dialog || pixel(renderer, left + 11, button_y) == 0x293d53 ||
            pixel(renderer, left + 80, button_y) != 0x293d53) { return; }
        click(left + 35, button_y);
        break;
    case 4:
        if (!dialog || pixel(renderer, left + 80, button_y) == 0x293d53)
        {
            return;
        }
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        break;
    case 6:
        if (!dialog)
        {
            return;
        }
        click(left + 432, button_y);
        break;
    case 7:
        if (dialog || art != 0xf0f0f0)
        {
            return;
        }
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 8:
        if (art != 0x229955)
        {
            return;
        }
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        break;
    case 9:
        if (art != 0xf0f0f0)
        {
            return;
        }
        click(967, 20);
        break;
    case 10:
        if (pixel(renderer, 765, 257) != 0x252b2e)
        {
            return;
        }
        click(847, 84);
        break;
    case 11:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/Removed.svg", 1);
        break;
    case 12:
        if (pixel(renderer, 660, 283) == 0x293d53 || access("Removed.svg", F_OK) != 0)
        {
            return;
        }
        puts("PASS AS3 reviewed two pages, cancelled and deleted the MovieClip with Undo and Redo");
        close_native_window(renderer);
        break;
    default:
        return;
    }
    fprintf(stderr, "AS3 library removal phase %d\n", phase);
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

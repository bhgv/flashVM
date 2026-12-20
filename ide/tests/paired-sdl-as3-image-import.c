/* Copyright (c) 2026 bhgv
 * EN: Drive scene bitmap import, history and Save As through the installed IDE.
 * RU: Проверить импорт растра, историю и сохранение через установленную IDE.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdlib.h>
#include <unistd.h>

/* EN: Wait for the accepted visual state before each native input action.
 * RU: Дождаться подтверждённого вида перед каждым действием. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;
    static Uint8 initial[360 * 24 * 3]; /* EN/RU: Initial hint pixels / пиксели подсказки. */
    Uint8 note[sizeof(initial)];
    const SDL_Rect message = {260, 210, 360, 24};
    const int palette = getenv("FVM_REPLAY_IMAGE_PALETTE") != NULL;
    const int prompt = pixel(renderer, 660, 283) == 0x293d53;
    if (phase == 0 && pixel(renderer, 226, 144) == 0xe04444 && pixel(renderer, 555, 51) == 0xffcb71)
    {
        if (palette)
        {
            click(712, 43);
        }
        else
        {
            click(965, 61);
        }
    }
    else if (phase == 1 && palette && pixel(renderer, 740, 51) == 0xffcb71)
    {
        click(560, 116);
    }
    else if (phase == 1 && !palette && pixel(renderer, 938, 61) == 0x252b2e)
    {
        click(870, 93);
    }
    else if (phase == 2 && prompt)
    {
        if (SDL_RenderReadPixels(renderer, &message, SDL_PIXELFORMAT_RGB24, initial, 360 * 3))
        {
            return;
        }
        submit_path("/Broken.png", 1);
    }
    else if (phase == 3 && prompt && !SDL_RenderReadPixels(renderer, &message, SDL_PIXELFORMAT_RGB24, note, 360 * 3) &&
             memcmp(initial, note, sizeof(note)) && pixel(renderer, 197, 115) == 0xf0f0f0)
    {
        submit_path("/Sprite.png", 1);
    }
    else if (phase == 4 && !prompt && pixel(renderer, 197, 115) == 0x202020)
    {
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    }
    else if (phase == 5 && pixel(renderer, 197, 115) == 0xf0f0f0)
    {
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
    }
    else if (phase == 6 && pixel(renderer, 197, 115) == 0x202020)
    {
        click(967, 20);
    }
    else if (phase == 7 && pixel(renderer, 765, 257) == 0x252b2e)
    {
        click(847, 84);
    }
    else if (phase == 8 && prompt)
    {
        submit_path("/Imported.svg", 1);
    }
    else if (phase == 9 && !prompt && access("Imported.svg", F_OK) == 0)
    {
        puts("PASS AS3 rejected a truncated image and imported the intact bitmap");
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 image import phase %d\n", phase);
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

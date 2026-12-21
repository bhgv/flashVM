/* Copyright (c) 2026 bhgv
 * EN: Open and apply bound AS2 source on a regular contour of an existing timeline.
 * RU: Открыть и применить код AS2 к обычному контуру готового таймлайна.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

/* EN: Post a secondary press/release at the canvas target.
 * RU: Отправить нажатие и отпускание ПКМ по цели на холсте. */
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

/* EN: Wait for the menu, activated script editor, and the actual apply receipt.
 * RU: Дождаться меню, активного редактора скрипта и подтверждения применения. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (phase == 0 && pixel(renderer, 226, 144) == 0xe04444)
    {
        ++phase;
        fprintf(stderr, "AS3 object editor phase %d\n", phase);
        secondary(226, 144);
    }
    else if (phase == 1 && pixel(renderer, 228, 145) == 0x293d53)
    {
        ++phase;
        fprintf(stderr, "AS3 object editor phase %d\n", phase);
        click(247, 190);
    }
    else if (phase == 2 && pixel(renderer, 300, 392) == 0x6ba3be)
    {
        ++phase;
        fprintf(stderr, "AS3 object editor phase %d\n", phase);
        click(302, 420);
        type_text("trace(42);");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    }
    else if (phase == 3 && pixel(renderer, 431, 8) == 0x28554a)
    {
        ++phase;
        fprintf(stderr, "AS3 object editor phase %d\n", phase);
        puts("PASS AS3 opened and applied AS2 to the clicked contour on an existing timeline");
        fflush(stdout);
        close_native_window(renderer);
    }
    else if (phase == 4 && pixel(renderer, 870, 52) == 0x293d53)
    {
        ++phase;
        click(630, 119);
    }
    present(renderer);
}

/* Copyright (c) 2026 bhgv
 * EN: Verify AS3 pane geometry across a wide native resize and layout adoption.
 * RU: Проверить геометрию окон AS3 при расширении SDL и применении раскладки.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

enum { Title = 0x6ba3be }; /* EN/RU: Solid title fill / заливка заголовка. */


/* EN: Post one move or button transition in native window coordinates.
 * RU: Отправить одно перемещение или изменение кнопки в координатах окна SDL. */
static void pointer(Uint32 type, int x, int y)
{
    SDL_Event event = {0};
    event.type = type;
    if (type == SDL_MOUSEMOTION)
    {
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x;
        event.motion.y = y;
    }
    else
    {
        event.button.button = SDL_BUTTON_LEFT;
        event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
        event.button.x = x;
        event.button.y = y;
    }
    post(&event);
}


/* EN: Resize the window and wait for raster evidence at each acknowledged position.
 * RU: Изменять размер окна и ждать пиксельного подтверждения каждого положения. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *); /* EN/RU: SDL entry / функция SDL. */
    static int phase; /* EN/RU: Last transition / последний переход. */
    static unsigned uncovered; /* EN/RU: Background before dragging / фон до перетаскивания. */
    int width;
    int height;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (!present || SDL_GetRendererOutputSize(renderer, &width, &height))
    {
        exit(2);
    }
    if (phase == 0 && pixel(renderer, 240, 138) == 0xe18437)
    {
        ++phase;
        puts("AS3 wide: initial SVG rendered");
        click(452, 20);
    }
    else if (phase == 1 && pixel(renderer, 874, 10) == 0xf6f6f6)
    {
        ++phase;
        puts("AS3 wide: SVG maximized");
        fflush(stdout);
        present(renderer);
        SDL_SetWindowSize(SDL_RenderGetWindow(renderer), 2560, 1440);
        return;
    }
    else if (phase == 2 && width == 2560 && height == 1440 &&
             pixel(renderer, 2100, 16) == Title && pixel(renderer, width - 86, 10) == 0xf6f6f6)
    {
        ++phase;
        puts("AS3 wide: SVG refit at 2560 pixels");
        fflush(stdout);
        present(renderer);
        SDL_SetWindowSize(SDL_RenderGetWindow(renderer), 3840, 2160);
        return;
    }
    else if (phase == 3 && width == 3840 && height == 2160 &&
             pixel(renderer, 3300, 16) == Title && pixel(renderer, width - 86, 10) == 0xf6f6f6)
    {
        ++phase;
        puts("PASS AS3 maximized SVG followed 2560 and 3840 pixel viewports");
        click(width - 84, 12);
    }
    else if (phase == 4 && pixel(renderer, 3300, 16) != Title && pixel(renderer, 240, 138) == 0xe18437)
    {
        ++phase;
        puts("AS3 wide: SVG restored");
        uncovered = pixel(renderer, 2640, 208);
        pointer(SDL_MOUSEBUTTONDOWN, 300, 20);
        pointer(SDL_MOUSEMOTION, 2700, 90);
    }
    else if (phase == 5 && pixel(renderer, 2640, 208) != uncovered)
    {
        ++phase;
        puts("AS3 wide: drag preview reached the right half");
        pointer(SDL_MOUSEBUTTONUP, 2700, 90);
    }
    else if (phase == 6 && pixel(renderer, 2640, 208) == 0xe18437)
    {
        ++phase;
        puts("AS3 wide: SVG moved to the right half");
        click(width - 32, 20);
    }
    else if (phase == 7 && pixel(renderer, width - 30, 29) == 0xffca6d &&
             pixel(renderer, width - 85, 12) == 0x4e5355)
    {
        ++phase;
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
    }
    else if (phase == 8 && pixel(renderer, 660, 283) == 0x293d53)
    {
        ++phase;
        puts("AS3 wide: file dialog opened");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
    }
    else if (phase == 9 && pixel(renderer, 660, 283) != 0x293d53 && pixel(renderer, 2640, 208) == 0xe18437)
    {
        ++phase;
        puts("PASS AS3 kept the normal SVG pane beyond x=2048 across full layouts");
        close_native_window(renderer);
    }
    fflush(stdout);
    present(renderer);
}

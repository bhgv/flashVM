/* Copyright (c) 2026 bhgv
 * EN: Verify auxiliary cards, shared camera and retained window motion in an SDL window.
 * RU: Проверить карточки, общую камеру и нативное движение окон в SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

/* EN: Post separate transitions so every preview can be seen before release.
 * RU: Отправлять переходы отдельно, чтобы увидеть каждый предпросмотр до отпускания. */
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

/* EN: Identify the active amber Scene tab, including during translucent drag.
 * RU: Найти янтарную вкладку сцены, включая полупрозрачное перетаскивание. */
static int amber(SDL_Renderer *renderer, int x, int y)
{
    const unsigned color = pixel(renderer, x, y);
    const unsigned red = color >> 16;
    const unsigned green = (color >> 8) & 255;
    return red >= 225 && green >= 170 && green < 220 && (color & 255) < 150;
}

/* EN: Locate the bottom of the same orange SVG fixture before and after the camera moves.
 * RU: Найти низ той же оранжевой фигуры SVG до и после движения камеры. */
static int drawing_bottom(SDL_Renderer *renderer)
{
    for (int y = 238; y >= 0; --y)
    {
        if (pixel(renderer, 240, y) == 0xe18437)
        {
            return y;
        }
    }
    return -1;
}

/* EN: Wait for paint evidence instead of sending a timed series of drag samples.
 * RU: Дождаться показанного кадра перед следующим отсчётом жеста. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static unsigned map_color;
    static int bottom, offset;
    const unsigned map = pixel(renderer, 979, 405);
    const unsigned drawing = pixel(renderer, 240, 138);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    present(renderer);
    switch (phase)
    {
    case 0:
        if (drawing == 0xe18437 && amber(renderer, 555, 51))
        {
            map_color = map;
            bottom = drawing_bottom(renderer);
            phase++;
            click(884, 25);
        }
        break;
    case 1:
        if (!amber(renderer, 555, 51) && map != map_color)
        {
            phase++;
            click(30, 320);
        }
        break;
    case 2:
        if (amber(renderer, 555, 51) && map == map_color)
        {
            phase++;
            puts("PASS AS3 Scene minimized and restored through its own shelf card and minimap tile");
            fflush(stdout);
            pointer(SDL_MOUSEBUTTONDOWN, 535, 22);
            pointer(SDL_MOUSEMOTION, 375, 84);
        }
        break;
    case 3:
        if (amber(renderer, 395, 113))
        {
            phase++;
            pointer(SDL_MOUSEMOTION, 315, 142);
        }
        break;
    case 4:
        if (amber(renderer, 335, 171))
        {
            phase++;
            pointer(SDL_MOUSEBUTTONUP, 315, 142);
        }
        break;
    case 5:
        if (pixel(renderer, 335, 171) == 0xffcb71)
        {
            phase++;
            pointer(SDL_MOUSEBUTTONDOWN, 160, 22);
        }
        break;
    case 6:
        if (!amber(renderer, 335, 171))
        {
            phase++;
            puts("PASS AS3 exposed a covered window on mouse down before releasing");
            fflush(stdout);
            pointer(SDL_MOUSEBUTTONUP, 160, 22);
            click(615, 142);
        }
        break;
    case 7:
        if (amber(renderer, 335, 171))
        {
            phase++;
            SDL_Event wheel = {0};
            wheel.type = SDL_MOUSEWHEEL;
            wheel.wheel.y = -2;
            wheel.wheel.preciseY = -2;
            wheel.wheel.mouseX = 880;
            wheel.wheel.mouseY = 540;
            post(&wheel);
        }
        break;
    case 8:
    {
        const int shown = drawing_bottom(renderer);
        offset = bottom - shown;
        if (shown >= 0 && offset >= 40 && offset <= 120 && amber(renderer, 335, 171 - offset))
        {
            phase++;
            puts("PASS AS3 Scene and SVG moved by the same camera offset");
            fflush(stdout);
            close_native_window(renderer);
        }
        break;
    }
    }
}

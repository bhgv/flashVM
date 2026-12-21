/* Copyright (c) 2026 bhgv
 * EN: Exercise the Movie Preview and Output as independent windows on the SVG table.
 * RU: Проверить предпросмотр фильма и вывод как независимые окна стола SVG.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>

enum { Title = 0x6ba3be };

static void motion(Uint32 type, int x, int y)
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

/* EN: Find the horizontal title fill, then locate the left edge of the same band.
 * RU: Найти заливку заголовка и левый край той же полосы. */
static int output_title(SDL_Renderer *renderer, int *left)
{
    for (int y = 425; y < 510; ++y)
    {
        if (pixel(renderer, 620, y) != Title || pixel(renderer, 640, y) != Title)
        {
            continue;
        }
        for (int x = 170; x < 280; ++x)
        {
            if (pixel(renderer, x, y) == Title)
            {
                *left = x - 4;
                return y;
            }
        }
    }
    return 0;
}

/* EN: Compare the shelf and map raster without depending on thumbnail contents.
 * RU: Сравнить растр полки и карты независимо от содержимого эскизов. */
static uint32_t raster(SDL_Renderer *renderer, int x, int y, int w, int h)
{
    const SDL_Rect sample = {x, y, w, h};
    unsigned char rgb[56 * 70 * 3];
    uint32_t hash = 2166136261u;
    if (SDL_RenderReadPixels(renderer, &sample, SDL_PIXELFORMAT_RGB24, rgb, w * 3) != 0)
    {
        return 0;
    }
    for (int i = 0; i < w * h * 3; ++i)
    {
        hash = (hash ^ rgb[i]) * 16777619u;
    }
    return hash;
}

/* EN: Match the blue title during native drag composition, which blends the window.
 * RU: Найти синий заголовок при нативном перетаскивании с прозрачностью. */
static int moving_title(SDL_Renderer *renderer, int y)
{
    const unsigned int color = pixel(renderer, 620, y);
    const unsigned int red = color >> 16;
    const unsigned int green = (color >> 8) & 255;
    const unsigned int blue = color & 255;
    return red >= 94 && red < 155 && green > red + 27 && blue > green + 14;
}

/* EN: Advance the replay only after each visible operation.
 * RU: Продолжать сценарий после каждого показанного действия. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase, left, top, card;
    static uint32_t shelf[8], map, hidden_map;
    int x = 0, y = 0;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    switch (phase)
    {
    case 0:
        if (pixel(renderer, 555, 51) == 0xffcb71)
        {
            ++phase;
            click(620, 43);
        }
        break;
    case 1:
        if (pixel(renderer, 742, 103) == 0x324b61)
        {
            ++phase;
            click(766, 109);
        }
        break;
    case 2:
        y = output_title(renderer, &x);
        if (y >= 450 && pixel(renderer, 660, 51) == Title)
        {
            left = x;
            top = y;
            map = raster(renderer, 950, 403, 40, 37);
            for (int i = 0; i < 8; ++i)
            {
                shelf[i] = raster(renderer, 7, 8 + 72 * i, 56, 68);
            }
            ++phase;
            click(left + 605, top + 5);
        }
        break;
    case 3:
        if (!output_title(renderer, &x) && raster(renderer, 950, 403, 40, 37) != map &&
            pixel(renderer, 660, 51) == Title)
        {
            for (int i = 0; i < 8; ++i)
            {
                if (raster(renderer, 7, 8 + 72 * i, 56, 68) != shelf[i])
                {
                    card = 22 + 72 * i;
                }
            }
            if (card)
            {
                hidden_map = raster(renderer, 950, 403, 40, 37);
                ++phase;
                click(30, card);
            }
        }
        break;
    case 4:
        y = output_title(renderer, &x);
        if (y && raster(renderer, 950, 403, 40, 37) != hidden_map)
        {
            left = x;
            top = y;
            puts("PASS AS3 Output restored through its own shelf card and minimap tile");
            printf("AS3 Output drag origin %d %d\n", left, top);
            ++phase;
            motion(SDL_MOUSEBUTTONDOWN, left + 215, top + 6);
            motion(SDL_MOUSEMOTION, left + 215, top - 44);
        }
        break;
    case 5:
        if (moving_title(renderer, top - 50))
        {
            puts("AS3 Output first drag frame");
            ++phase;
            motion(SDL_MOUSEMOTION, left + 215, top - 84);
        }
        break;
    case 6:
        if (moving_title(renderer, top - 90))
        {
            puts("AS3 Output second drag frame");
            ++phase;
            motion(SDL_MOUSEBUTTONUP, left + 215, top - 84);
            SDL_Event wheel = {0};
            wheel.type = SDL_MOUSEWHEEL;
            wheel.wheel.y = -2;
            wheel.wheel.preciseY = -2;
            wheel.wheel.mouseX = 880;
            wheel.wheel.mouseY = 561;
            post(&wheel);
        }
        break;
    case 7:
        for (int offset = 40; offset <= 120; ++offset)
        {
            if (pixel(renderer, 620, top - 90 - offset) == Title &&
                pixel(renderer, 183, 440 - offset) == 0x26374a &&
                pixel(renderer, 183, 440) != 0x26374a)
            {
                break;
            }
            if (offset == 120)
            {
                present(renderer);
                return;
            }
        }
        ++phase;
        puts("PASS AS3 Movie Preview and Output followed the shared desktop camera");
        close_native_window(renderer);
        break;
    }
    fflush(stdout);
    present(renderer);
}

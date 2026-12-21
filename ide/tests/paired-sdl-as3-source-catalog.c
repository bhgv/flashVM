/* Copyright (c) 2026 bhgv
 * EN: Expand an API branch and use its two context actions.
 * RU: Раскрыть ветвь API и воспользоваться обеими контекстными командами.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

/* EN: Post physical right-click transitions on a catalog row.
 * RU: Отправить переходы ПКМ по строке каталога. */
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

/* EN: Detect a changed visible row even if it retains its alternating background.
 * RU: Найти изменение видимой строки при сохранении фона. */
static unsigned long row(SDL_Renderer *renderer)
{
    const SDL_Rect sample = {111, 121, 112, 16};
    unsigned char pixels[112 * 16 * 3];
    unsigned long result = 0;
    if (SDL_RenderReadPixels(renderer, &sample, SDL_PIXELFORMAT_RGB24, pixels, 112 * 3))
    {
        exit(2);
    }
    for (size_t i = 0; i < sizeof(pixels); ++i)
    {
        result = result * 31 + pixels[i];
    }
    return result;
}

/* EN: Act only on visible branch and reader transitions.
 * RU: Действовать только после видимых переходов дерева и окна справки. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static unsigned long closed, expanded;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (phase == 0 && pixel(renderer, 251, 112) == 0xf6f8fc)
    {
        ++phase;
        click(178, 45);
    }
    else if (phase == 1 && pixel(renderer, 175, 40) == 0xaed4f2 &&
             pixel(renderer, 251, 112) == 0xf6f8fc)
    {
        closed = row(renderer);
        ++phase;
        click(110, 110);
    }
    else if (phase == 2 && pixel(renderer, 251, 112) == 0xf6f8fc && row(renderer) != closed)
    {
        expanded = row(renderer);
        ++phase;
        secondary(142, 128);
    }
    else if (phase == 3 && pixel(renderer, 144, 129) == 0x293d53)
    {
        ++phase;
        click(168, 143);
    }
    else if (phase == 4 && pixel(renderer, 183, 125) == 0x293d53)
    {
        ++phase;
        click(755, 110);
    }
    else if (phase == 5 && pixel(renderer, 183, 125) != 0x293d53 && row(renderer) == expanded)
    {
        ++phase;
        secondary(142, 128);
    }
    else if (phase == 6 && pixel(renderer, 144, 129) == 0x293d53)
    {
        ++phase;
        click(168, 173);
    }
    else if (phase == 7 && pixel(renderer, 183, 125) == 0x293d53)
    {
        ++phase;
        puts("PASS AS3 expanded an API branch and opened Help and Tutorial from the member menu");
        fflush(stdout);
        close_native_window(renderer);
    }
    present(renderer);
}

/* Copyright (c) 2026 bhgv
 * EN: Drive source marks, a shelf divider and a real Dis breakpoint through SDL.
 * RU: Проверить отметки, разделитель полки и настоящую точку Dis через SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

enum
{
    Paper = 0xe7edf1,      /* EN/RU: Gutter / колонка. */
    Ink = 0x425968,        /* EN/RU: Numbers / номера. */
    Unsaved = 0xf39932,    /* EN/RU: Draft change / несохранённая правка. */
    Saved = 0x3278cf,      /* EN/RU: Saved change / сохранённая правка. */
    Bookmark = 0x246dcc,   /* EN/RU: Bookmark / закладка. */
    Breakpoint = 0xc92e42  /* EN/RU: Confirmed debugger point / подтверждённая точка. */
};


/* EN: Identify the visible gutter by its paper near the top of the editor.
 * RU: Найти видимую колонку по фону у начала редактора. */
static int gutter(SDL_Renderer *renderer)
{
    for (int x = 170; x < 355; ++x)
    {
        if (pixel(renderer, x + 3, 34) == Paper && pixel(renderer, x + 23, 34) == Paper)
        {
            return x + 3;
        }
    }
    return 0;
}


/* EN: Find a single marker in its probe column, reading only the bounded visible rows.
 * RU: Найти отметку в её столбце, читая только видимые строки. */
static int mark(SDL_Renderer *renderer, int x, unsigned color)
{
    for (int y = 35; y < 225; ++y)
    {
        if (pixel(renderer, x, y) == color)
        {
            return y;
        }
    }
    return 0;
}


/* EN: Read a dark number in the first few rows of the gutter.
 * RU: Найти тёмный номер в первых строках колонки. */
static int numbered(SDL_Renderer *renderer, int left)
{
    const SDL_Rect region = {left + 24, 35, 14, 33};
    unsigned char data[14 * 33 * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, data, 14 * 3))
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(data); i += 3)
    {
        if (data[i] < ((Ink >> 16) + 60) && data[i + 1] < (((Ink >> 8) & 255) + 60))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Post a held drag sample or transition on the divider.
 * RU: Передать движение или нажатие мыши на разделителе. */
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


/* EN: Require raster evidence after each input, save and debugger receipt.
 * RU: Проверять видимый растр после ввода, записи и подтверждения отладчика. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;  /* EN/RU: Last transition / последний переход. */
    static int origin; /* EN/RU: Initial divider position / исходное положение разделителя. */
    static int row;    /* EN/RU: First bookmarked row pixel / пиксель первой закладки. */
    static int step;   /* EN/RU: Logical line spacing / высота строки. */
    int left = gutter(renderer);
    int blue = left ? mark(renderer, left + 18, Bookmark) : 0;
    if (phase == 0 && left && numbered(renderer, left))
    {
        origin = left;
        click(left + 18, 40);
    }
    else if (phase == 1 && blue)
    {
        row = blue;
        click(left + 72, 43);
        chord(SDLK_HOME, SDL_SCANCODE_HOME, KMOD_CTRL);
        type_text("# inserted\n");
    }
    else if (phase == 2 && blue > row && mark(renderer, left + 1, Unsaved))
    {
        step = blue - row;
        puts("PASS AS3 gutter numbers, bookmark relocation and unsaved change");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    }
    else if (phase == 3 && blue && mark(renderer, left + 1, Saved) && !mark(renderer, left + 1, Unsaved))
    {
        puts("PASS AS3 gutter switched to saved change after the disk receipt");
        pointer(SDL_MOUSEBUTTONDOWN, origin - 2, 123);
        pointer(SDL_MOUSEMOTION, origin + 26, 123);
    }
    else if (phase == 4 && left >= origin + 20 && blue)
    {
        pointer(SDL_MOUSEBUTTONUP, origin + 26, 123);
        pointer(SDL_MOUSEBUTTONDOWN, left - 2, 123);
        pointer(SDL_MOUSEMOTION, origin - 23, 123);
    }
    else if (phase == 5 && left && left <= origin - 16 && blue)
    {
        puts("PASS AS3 resized the shelf in both directions and kept the gutter aligned");
        pointer(SDL_MOUSEBUTTONUP, origin - 23, 123);
        click(left + 58, 42);
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 6 && left && pixel(renderer, 700, 15) == 0x395769)
    {
        click(left + 10, row + 8 * step + 3);
    }
    else if (phase == 7 && left && mark(renderer, left + 10, Breakpoint))
    {
        click(left + 10, row + 8 * step + 3);
    }
    else if (phase == 8 && left && !mark(renderer, left + 10, Breakpoint))
    {
        puts("PASS AS3 gutter drew and cleared a confirmed Dis breakpoint");
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
    }
    else if (phase == 9 && pixel(renderer, 700, 15) != 0x395769)
    {
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 gutter phase %d\n", phase);
    ++phase;
    fflush(stdout);
}


/* EN: Sample the completed SDL back buffer, then present once.
 * RU: Проверить готовый буфер SDL, затем показать кадр один раз. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    advance(renderer);
    present(renderer);
}

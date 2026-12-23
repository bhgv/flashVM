/* Copyright (c) 2026 bhgv
 * EN: Drive breakpoints through the installed Debug Movie source window.
 * RU: Управлять точками останова через окно исходника установленного Debug Movie.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

enum
{
    Paper = 0xfff3cf,      /* EN/RU: Source gutter / колонка строк. */
    PointRed = 0xc92e42,   /* EN/RU: Confirmed breakpoint / подтверждённая точка. */
    Accepted = 0x335144,   /* EN/RU: Set receipt / подтверждение установки. */
    Cleared = 0x395769,    /* EN/RU: Clear receipt / подтверждение снятия. */
    Refused = 0x623b36     /* EN/RU: Unmapped line / строка без кода. */
};


/* EN: Identify the visible Movie Source gutter and its first visible text row.
 * RU: Найти видимую колонку Movie Source и начало первой показанной строки. */
static int source_gutter(SDL_Renderer *renderer, int *left, int *top)
{
    enum { Width = 380, Height = 178 };
    const SDL_Rect region = {170, 108, Width, Height};
    unsigned char data[Width * Height * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, data, Width * 3) != 0)
    {
        return 0;
    }
    for (int row = 2; row < Height - 1; row += 2)
    {
        for (int column = 0; column < 305; column += 2)
        {
            const unsigned char *start = data + (row * Width + column) * 3;
            const unsigned char *within = start + 12 * 3;
            const unsigned char *above = start - 2 * Width * 3;
            const unsigned char *code = start + (Width + 70) * 3;
            if (start[0] == 0xff && start[1] == 0xf3 && start[2] == 0xcf &&
                within[0] == 0xff && within[1] == 0xf3 && within[2] == 0xcf &&
                (above[0] != 0xff || above[1] != 0xf3) && code[0] == 0x21 && code[1] == 0x2f && code[2] == 0x3d)
            {
                const int x = region.x + column;
                const int y = region.y + row;
                *left = x;
                while (pixel(renderer, *left - 1, y) == Paper)
                {
                    --*left;
                }
                *top = y;
                while (pixel(renderer, *left, *top - 1) == Paper)
                {
                    --*top;
                }
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Find a breakpoint dot in its lane, excluding the editor surface.
 * RU: Найти точку в её колонке вне поверхности редактора. */
static int red_row(SDL_Renderer *renderer, int left, int top)
{
    for (int y = top + 2; y < top + 290; ++y)
    {
        for (int x = left + 8; x < left + 27; ++x)
        {
            if (pixel(renderer, x, y) == PointRed)
            {
                return y;
            }
        }
    }
    return 0;
}


/* EN: Require the execution arrow in the left half of the same line as the red point.
 * RU: Проверить стрелку выполнения в левой части строки с красной точкой. */
static int execution(SDL_Renderer *renderer, int left, int row)
{
    for (int y = row - 3; y < row + 12; ++y)
    {
        for (int x = left + 2; x < left + 8; ++x)
        {
            if (pixel(renderer, x, y) == 0x785210)
            {
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Verify the selected source through the ordinary desktop clipboard.
 * RU: Сверить выделенный исходник через обычный буфер обмена стола. */
static int copied(const char *source, int fragment)
{
    char *text = SDL_GetClipboardText();
    const int found = text && (fragment ? strstr(text, source) != NULL : !strcmp(text, source));
    SDL_free(text);
    return found;
}


/* EN: Wait for measured raster transitions after real mouse and keyboard events.
 * RU: Дождаться изменений отрисовки после реальных событий мыши и клавиатуры. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;          /* EN/RU: Last admitted transition / последний принятый переход. */
    static int x;              /* EN/RU: Movie Source gutter origin x / начало колонки по x. */
    static int y;              /* EN/RU: Movie Source gutter origin y / начало колонки по y. */
    static unsigned previous;  /* EN/RU: Earlier guest stop / предыдущая остановка гостя. */
    unsigned stop = phase > 0 ? movie_stop_stamp(renderer) : 0;
    unsigned note = phase >= 3 ? pixel(renderer, x + 510, y + 322) : 0;
    if (phase == 0 && source_visible(renderer, 300, 23))
    {
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 1 && stop)
    {
        previous = stop;
        chord(SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
    }
    // EN/RU: Wait past the opening slot for the retained window placement / дождаться размещения окна.
    else if (phase == 2 && source_gutter(renderer, &x, &y) && x >= 240)
    {
        context_click(x + 12, y + 116);
        click(x + 23, y + 125);
    }
    else if (phase == 3 && note == Accepted && red_row(renderer, x, y))
    {
        puts("PASS Debug Movie source gutter drew the guest-confirmed breakpoint");
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 4 && stop && stop != previous && execution(renderer, x, red_row(renderer, x, y)))
    {
        previous = stop;
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 5 && copied("            trace(\"second line\");", 0))
    {
        puts("PASS Debug Movie stopped at the breakpoint chosen in the source gutter");
        puts("PASS Debug Movie source followed Continue to the exact stopped line");
        puts("PASS Debug Movie indicated the next line with a gutter arrow");
        chord(SDLK_F9, SDL_SCANCODE_F9, KMOD_SHIFT);
    }
    else if (phase == 6 && note == Cleared && !red_row(renderer, x, y))
    {
        puts("PASS Debug Movie source gutter cleared the guest-confirmed breakpoint");
        context_click(x + 12, y + 9);
        click(x + 23, y + 18);
    }
    else if (phase == 7 && note == Refused && !red_row(renderer, x, y))
    {
        puts("PASS Debug Movie refused an unmapped line without drawing a breakpoint");
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
    }
    else if (phase == 8 && stop && stop != previous)
    {
        previous = stop;
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 9 && copied("            trace(\"third line\");", 0))
    {
        puts("PASS Debug Movie source followed Step without closing");
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_CTRL);
        type_text("// retained draft");
        click(886, 104);
    }
    else if (phase == 10 && stop && stop != previous)
    {
        SDL_SetClipboardText("");
        select_all();
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 11 && copied("// retained draft", 1))
    {
        puts("PASS Debug Movie kept the live draft while stepping from the right shelf");
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
    }
    else if (phase == 12 && !stop)
    {
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 movie source phase %d\n", phase);
    ++phase;
    fflush(stdout);
}


/* EN: Check the real SDL back buffer before presenting it.
 * RU: Проверить штатный буфер SDL перед показом. */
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

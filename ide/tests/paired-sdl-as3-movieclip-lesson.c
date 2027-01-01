/* Copyright (c) 2026 bhgv
 * EN: Open the installed MovieClip lesson and verify its examples and offline guide link.
 * RU: Открыть урок MovieClip из поставки и проверить примеры и автономную ссылку.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Copy from the focused reader and clear any prior answer first.
 * RU: Скопировать из активного ридера, предварительно очистив буфер. */
static void copy_page(void)
{
    SDL_SetClipboardText("");
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Check both required fragments in the current clipboard, releasing its SDL buffer.
 * RU: Найти два фрагмента в буфере обмена и освободить его копию SDL. */
static int copied(const char *first, const char *second)
{
    char *text = SDL_GetClipboardText();
    int found = text && strstr(text, first) && strstr(text, second);
    SDL_free(text);
    return found;
}


/* EN: Find the first underlined link in the visible lesson, returning SDL coordinates.
 * RU: Найти первую подчёркнутую ссылку в видимой части урока и вернуть координаты SDL. */
static int first_link(SDL_Renderer *renderer, int *x, int *y)
{
    enum { Left = 188, Top = 218, Width = 560, Height = 264, Stride = Width * 3 };
    const SDL_Rect region = {Left, Top, Width, Height};
    static unsigned char pixels[Height * Stride]; /* EN/RU: Reader pixels / пиксели ридера. */
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Stride))
    {
        return 0;
    }
    for (int line = 4; line < Height; ++line)
    {
        int count = 0;
        for (int col = 0; col < Width; ++col)
        {
            const unsigned char *color = pixels + line * Stride + col * 3;
            if (color[2] >= 120 && color[2] - color[0] >= 60 && color[1] - color[0] >= 32)
            {
                ++count;
            }
            else
            {
                count = 0;
            }
            if (count == 10)
            {
                *x = Left + col - 5;
                *y = Top + line - 4;
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Open the authored MovieClip lesson from the Library section and follow its guide.
 * RU: Открыть урок MovieClip из раздела библиотеки и перейти по ссылке на руководство. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase, reported;
    static int turns;
    int x, y;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (phase == 0 && pixel(renderer, 112, 40) == 0xaed4f2 && pixel(renderer, 251, 66) == 0xffffff)
    {
        ++phase;
        click(970, 378);
    }
    else if (phase == 1 && pixel(renderer, 950, 378) == 0xffd488)
    {
        ++phase;
        click_tutorials();
    }
    else if (phase == 2 && pixel(renderer, 183, 125) == 0xffffff)
    {
        ++phase;
        click(747, 505); /* Second section page / Вторая страница разделов. */
    }
    else if (phase == 3 && pixel(renderer, 183, 125) == 0xffffff)
    {
        ++phase;
        click(265, 410); /* Library / Библиотека. */
    }
    else if (phase == 4 && pixel(renderer, 183, 125) == 0xffffff)
    {
        ++phase;
        click(265, 410);
    }
    else if (phase == 5 && pixel(renderer, 183, 125) == 0xffffff)
    {
        ++phase;
        copy_page();
    }
    else if (phase == 6 && copied("this._rotation = 30;", "this.rotation = 30;") &&
             copied("1.", "2.") && copied("trace(\"MovieClip AS2: 30\");", "trace(\"MovieClip AS3: 30\");"))
    {
        ++phase;
        click(747, 505);
        copy_page();
    }
    else if (phase == 7 && copied("3.", "4.") && copied("Movie Preview", "Output") && first_link(renderer, &x, &y))
    {
        ++phase;
        click(x, y);
        copy_page();
    }
    else if (phase == 7 && turns < 3 &&
             (copied("1.", "2.") || copied("3.", "4.")))
    {
        ++turns;
        click(747, 505);
        copy_page();
    }
    else if (phase == 8 && (copied("Рисунок, код и ID MovieClip", "MovieClip1") ||
                            copied("MovieClip artwork, code and linkage", "MovieClip1")))
    {
        ++phase;
        puts("PASS AS3 read the MovieClip exercise and followed its offline linkage guide");
        fflush(stdout);
        close_native_window(renderer);
    }
    if (phase != reported)
    {
        reported = phase;
        fprintf(stderr, "AS3 MovieClip lesson replay step %d\n", phase);
    }
    present(renderer);
}

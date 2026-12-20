/* Copyright (c) 2026 bhgv
 * EN: Sample the same window and Files flyout in both installed desktop views.
 * RU: Сверить окно и меню «Файлы» в обеих установленных версиях стола.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


/* EN: Check both title bevels, the rounded corner, paper and two shadow layers
 * in the first console on the borrowed renderer. No text pixels are sampled.
 * RU: Проверить фаски шапки, скруглённый угол, бумагу и две тени первой консоли
 * на переданном рендерере. Точки лежат вне надписей. */
static int window_edges(SDL_Renderer *renderer)
{
    return pixel(renderer, 96, 272) == pixel(renderer, 90, 272) &&
           pixel(renderer, 96, 300) == 0xcacfd0 && pixel(renderer, 97, 300) == 0xeef1ef &&
           pixel(renderer, 130, 304) == 0xf2f3f1 && pixel(renderer, 125, 276) == 0x9bc1d3 &&
           pixel(renderer, 420, 293) == 0x6ba3be && pixel(renderer, 155, 31) == 0x6198b3 &&
           pixel(renderer, 120, 521) < pixel(renderer, 120, 523) &&
           pixel(renderer, 120, 523) < pixel(renderer, 120, 526);
}


/* EN: Check the Files selection, pointer and separate reflections in three columns
 * relative to the renderer width. The AS3 grid allows wider localized captions.
 * RU: Сверить выбор, указатель и отдельные блики трёх столбцов от правой границы
 * рендерера. Сетка AS3 допускает более широкие переведённые надписи. */
static int files_grid(SDL_Renderer *renderer, int width)
{
    const int step = width == 960 ? 49 : access(".flashvm-as3-language", F_OK) == 0 ? 62 : 54;
    if (pixel(renderer, width - 30, 29) != 0xffca6d || pixel(renderer, width - 62, 21) != 0x252b2e ||
        pixel(renderer, width - 62, 30) == 0x252b2e || pixel(renderer, width - 73, 245) != 0x252b2e)
    {
        return 0;
    }
    for (int column = 0; column < 3; column++)
    {
        const int x = width - 85 - column * step;
        if (pixel(renderer, x, 12) != 0x4e5355 || pixel(renderer, x, 30) != 0x252b2e ||
            pixel(renderer, x, 44) != 0x4e5355 || pixel(renderer, x, 62) != 0x252b2e)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Use native input to open and dismiss Files, then close after restoring the desktop.
 * RU: Открыть и убрать «Файлы» штатным вводом, закрыть окно после восстановления стола. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *); /* EN/RU: SDL entry / функция SDL. */
    static int phase; /* EN/RU: Last transition / последний переход. */
    int width;
    int height;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (!present || SDL_GetRendererOutputSize(renderer, &width, &height) || width < 960 || height < 600)
    {
        exit(2);
    }
    if (phase == 0 && pixel(renderer, 240, 138) == 0xe18437 && window_edges(renderer))
    {
        puts("PASS desktop window bevels, paper and shadows");
        phase++;
        click(width - 32, 20);
    }
    else if (phase == 1 && files_grid(renderer, width))
    {
        puts("PASS desktop Files button, pointer and three columns");
        phase++;
        click(width - 32, 20);
    }
    else if (phase == 2 && pixel(renderer, width - 62, 21) != 0x252b2e &&
             pixel(renderer, width - 30, 29) != 0xffca6d && window_edges(renderer))
    {
        puts("PASS desktop Files dismissed");
        phase++;
        close_native_window(renderer);
    }
    fflush(stdout);
    present(renderer);
}

/* Copyright (c) 2026 bhgv
 * EN: Exercise the real global help reader through the paired SDL desktop.
 * RU: Проверить настоящую глобальную справку через парный рабочий стол SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Read a clipboard snapshot owned by SDL and look for the actual reader text.
 * RU: Проверить текст ридера в снимке буфера SDL. */
static int copied(const char *text)
{
    char *value = SDL_GetClipboardText();
    int found = value && strstr(value, text);
    SDL_free(value);
    return found;
}


/* EN: Request the reader's ordinary copy action without inspecting its internal objects.
 * RU: Вызвать обычное копирование ридера без доступа к внутренним объектам. */
static void copy_reader(void)
{
    SDL_SetClipboardText("");
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Find a visible blue underlined link row in the article. x/y are output pixels.
 * RU: Найти строку видимой синей подчёркнутой ссылки. x/y — выходные координаты. */
static int link_row(SDL_Renderer *renderer, int wanted, int *x, int *y)
{
    enum { W = 560, H = 270, X = 188, Y = 190 };
    static unsigned char pixels[W * H * 3];
    SDL_Rect area = {X, Y, W, H};
    int previous = 0;
    int rows = 0;
    if (SDL_RenderReadPixels(renderer, &area, SDL_PIXELFORMAT_RGB24, pixels, W * 3))
    {
        return 0;
    }
    for (int line = 0; line < H; ++line)
    {
        int run = 0;
        int left = -1;
        for (int col = 0; col < W; ++col)
        {
            const unsigned char *rgb = pixels + (line * W + col) * 3;
            if (rgb[2] >= 120 && rgb[2] - rgb[0] >= 60 && rgb[1] - rgb[0] >= 32)
            {
                ++run;
                if (run >= 10)
                {
                    left = col - run / 2;
                    break;
                }
            }
            else
            {
                run = 0;
            }
        }
        if (left >= 0)
        {
            if (!previous)
            {
                ++rows;
            }
            previous = 1;
            if (rows == wanted)
            {
                *x = X + left;
                *y = Y + line - 2;
                return 1;
            }
        }
        else
        {
            previous = 0;
        }
    }
    return 0;
}


/* EN: Open the installed catalog, follow real links, switch language and search FIR text.
 * RU: Открыть каталог поставки, перейти по ссылкам, сменить язык и найти документацию FIR. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static unsigned frames;
    /* EN: The source fixture has no declarations. Observe its rendered text.
     * RU: В проверочном исходнике нет объявлений. Дождаться отрисовки его текста. */
    const int source_ready = phase == 0 && source_visible(renderer, 300, 23);
    int x, y;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    if (++frames == 1 || (phase == 0 && frames % 60 == 0))
    {
        fprintf(stderr, "global help frame %u phase %d source=%d\n", frames, phase, source_ready);
    }
    if (source_ready)
    {
        click(970, 378);
    }
    else if (phase == 1 && pixel(renderer, 950, 378) == 0xffd488)
    {
        click_tutorials();
    }
    else if (phase == 2 && pixel(renderer, 183, 125) == 0xffffff)
    {
        click(500, 152); /* Global help / Глобальная справка. */
    }
    else if (phase == 3 && pixel(renderer, 183, 125) == 0xffffff)
    {
        copy_reader();
    }
    else if (phase == 4 && copied("FlashVM global help"))
    {
        click(210, 152); /* Back to the section / Назад к разделу. */
    }
    else if (phase == 5 && pixel(renderer, 183, 125) == 0xffffff)
    {
        click(265, 194);
    }
    else if (phase == 6 && pixel(renderer, 183, 125) == 0xffffff)
    {
        copy_reader();
    }
    else if (phase == 7 && copied("FlashVM global help") && link_row(renderer, 1, &x, &y))
    {
        click(x, y);
    }
    else if (phase == 8 && pixel(renderer, 183, 125) == 0xffffff)
    {
        copy_reader();
    }
    else if (phase == 9 && copied("Глобальная справка FlashVM"))
    {
        click(680, 150);
    }
    else if (phase == 10 && pixel(renderer, 183, 125) == 0xffffff)
    {
        copy_reader();
    }
    else if (phase == 11 && copied("FlashVM global help") && link_row(renderer, 2, &x, &y))
    {
        click(x, y);
    }
    else if (phase == 12 && pixel(renderer, 183, 125) == 0xffffff)
    {
        copy_reader();
    }
    else if (phase == 13 && copied("Workspace and installation"))
    {
        click(310, 152);
    }
    else if (phase == 14 && pixel(renderer, 690, 183) == 0xf6f9fc)
    {
        click(253, 189);
        type_text("Machine-level FIR for NC64 Dis");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
    }
    else if (phase == 15 && pixel(renderer, 713, 220) == 0xf6f9fc)
    {
        click(232, 224);
    }
    else if (phase == 16 && pixel(renderer, 183, 125) == 0xffffff)
    {
        copy_reader();
    }
    else if (phase == 17 && copied("Machine-level FIR for NC64 Dis"))
    {
        puts("PASS AS3 global help: contents, local links, Russian/English and FIR search");
        fflush(stdout);
        close_native_window(renderer);
    }
    else
    {
        present(renderer);
        return;
    }
    ++phase;
    fprintf(stderr, "global help replay phase %d\n", phase);
    present(renderer);
}

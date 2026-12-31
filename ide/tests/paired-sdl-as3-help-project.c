/* Copyright (c) 2026 bhgv
 * EN: Import a whole help project through the paired AS3 SDL desktop.
 * RU: Импортировать проект справки через парный рабочий стол AS3 SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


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


/* EN: Resize the retained reader through the same native grip as the user.
 * RU: Изменить размер сохранённого ридера через его штатный угол. */
static void resize_reader(int x, int y, int dx, int dy)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = x;
    event.button.y = y;
    event.button.state = SDL_PRESSED;
    post(&event);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEMOTION;
    event.motion.x = x + dx;
    event.motion.y = y + dy;
    event.motion.state = SDL_BUTTON_LMASK;
    post(&event);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = x + dx;
    event.button.y = y + dy;
    event.button.state = SDL_RELEASED;
    post(&event);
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



/* EN: Search the actual installed project guide, follow its source and open
 * the complete project. The caller verifies every imported file.
 * RU: Найти руководство, перейти к исходнику, открыть весь проект и проверить
 * каждый импортированный файл во внешней проверке. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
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
    if (phase == 0 && (pixel(renderer, 251, 112) == 0xf6f8fc || pixel(renderer, 251, 112) == 0xf2f3f1))
    {
        click(970, 378);
    }
    else if (phase == 1 && pixel(renderer, 950, 378) == 0xffd488)
    {
        click(870, 410);
    }
    else if (phase == 2 && pixel(renderer, 183, 125) == 0xffffff)
    {
        click(747, 505);
    }
    else if (phase == 3 && pixel(renderer, 183, 125) == 0xffffff)
    {
        click(265, 230);
    }
    else if (phase == 4 && pixel(renderer, 183, 125) == 0xffffff)
    {
        click(265, 194);
    }
    else if (phase == 5 && pixel(renderer, 183, 125) == 0xffffff)
    {
        click(310, 152);
    }
    else if (phase == 6 && pixel(renderer, 690, 183) == 0xf6f9fc)
    {
        click(253, 189);
        type_text("Help project import acceptance");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
    }
    else if (phase == 7 && pixel(renderer, 713, 220) == 0xf6f9fc)
    {
        click(232, 224);
    }
    else if (phase == 8 && pixel(renderer, 183, 125) == 0xffffff)
    {
        copy_reader();
    }
    else if (phase == 9 && copied("Help project import acceptance"))
    {
        click(236, 350); /* ProgressDemo.as3. */
    }
    else if (phase == 10 && pixel(renderer, 183, 125) == 0xffffff)
    {
        copy_reader();
    }
    else if (phase == 11 && copied("Open complete project") && copied("model/nextStep.as3"))
    {
        resize_reader(785, 522, 80, 48);
    }
    else if (phase == 12 && pixel(renderer, 843, 533) == 0xffffff)
    {
        copy_reader();
    }
    else if (phase == 13 && copied("Open complete project") && copied("model/nextStep.as3"))
    {
        puts("PASS AS3 help reader resized without losing the article");
        resize_reader(865, 570, -80, -48);
    }
    else if (phase == 14 && pixel(renderer, 843, 533) != 0xffffff &&
        link_row(renderer, 2, &x, &y))
    {
        click(x, y);
    }
    else if (phase == 15 && getenv("FVM_HELP_ENTRY") != NULL && !access(getenv("FVM_HELP_ENTRY"), F_OK))
    {
        /* The article's left header remains available even when the editor covers its body. */
        click(184, 77);
        copy_reader();
    }
    else if (phase == 16 && copied("Open complete project") && copied("model/nextStep.as3"))
    {
        puts("PASS AS3 help reader remains open after example import");
        puts("PASS AS3 help project import");
        fflush(stdout);
        close_native_window(renderer);
    }
    else
    {
        present(renderer);
        return;
    }
    ++phase;
    fprintf(stderr, "AS3 help project replay phase %d\n", phase);
    present(renderer);
}

/* Copyright (c) 2026 bhgv
 * EN: Follow a lesson's real SDL link and open the read-only example as an independent editor draft.
 * RU: Перейти по ссылке урока через SDL и открыть исходник из поставки отдельным черновиком.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Open the clicked API row's context menu.
 * RU: Открыть контекстное меню выбранной строки API. */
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


/* EN: Locate the last authored link from its underline in the scrolled lesson.
 * RU: Найти последнюю ссылку по её подчёркиванию в прокрученном уроке. */
static int last_link(SDL_Renderer *renderer, int *x, int *y)
{
    enum { Width = 560, Height = 166, Left = 188, Top = 316, Row = Width * 3 };
    const SDL_Rect region = {Left, Top, Width, Height};
    static unsigned char pixels[Height * Row]; /* EN/RU: Last text area / последняя область текста. */
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Row))
    {
        return 0;
    }
    for (int line = Height - 1; line >= 4; --line)
    {
        int right = -1;
        int count = 0;
        for (int col = Width - 1; col >= 0; --col)
        {
            const unsigned char *color = pixels + line * Row + col * 3;
            if (color[2] >= 120 && color[2] - color[0] >= 60 && color[1] - color[0] >= 32)
            {
                if (!count)
                {
                    right = col;
                }
                ++count;
            }
            else if (count >= 8)
            {
                *x = Left + right - count / 2;
                *y = Top + line - 4;
                return 1;
            }
            else
            {
                count = 0;
            }
        }
    }
    return 0;
}


/* EN: Record the current clipboard only once it contains the actual Steps source.
 * RU: Записать содержимое буфера, когда в нём появился исходник Steps. */
static int record_source(const char *name)
{
    char *text = SDL_GetClipboardText();
    const int steps = text && strstr(text, "class Steps extends MovieClip") &&
        strstr(text, "return Number(done) / Number(total);");
    if (steps)
    {
        FILE *file = fopen(name, "wb");
        if (!file || fputs(text, file) == EOF || fclose(file))
        {
            exit(2);
        }
    }
    SDL_free(text);
    return steps;
}


/* EN: Follow the installed functions lesson, copy the file, then open and inspect the new draft.
 * RU: Перейти к уроку о функциях, скопировать файл, затем открыть и проверить новый черновик. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase, reported;
    int x, y;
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
    else if (phase == 1 && pixel(renderer, 175, 40) == 0xaed4f2 && pixel(renderer, 251, 112) == 0xf6f8fc)
    {
        ++phase;
        click(158, 66);
        type_text("Array.sort");
    }
    else if (phase == 2 && pixel(renderer, 251, 130) == 0xe9eff5 &&
             pixel(renderer, 251, 166) != 0xe9eff5)
    {
        ++phase;
        secondary(146, 128);
    }
    else if (phase == 3 && pixel(renderer, 149, 129) == 0x293d53)
    {
        ++phase;
        click(170, 173);
    }
    else if (phase == 4 && pixel(renderer, 183, 125) == 0xffffff && pixel(renderer, 199, 205) == 0x1f4059)
    {
        ++phase;
        click(747, 505);
    }
    else if (phase == 5 && last_link(renderer, &x, &y))
    {
        ++phase;
        click(x, y);
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 6 && record_source("CourseReader.txt"))
    {
        ++phase;
        click(320, 503);
    }
    /* EN: Wait for the source editor's Tags tab, after the temporary preview.
     * RU: Дождаться вкладки «Теги» редактора исходников после предпросмотра. */
    else if (phase == 7 && pixel(renderer, 100, 385) == 0x2546d4 && pixel(renderer, 105, 425) == 0xaed4f2)
    {
        ++phase;
        SDL_SetClipboardText("");
        click(962, 93);
    }
    else if (phase == 8 && pixel(renderer, 950, 93) == 0xffd488)
    {
        ++phase;
        click(861, 156);
    }
    else if (phase == 9 && pixel(renderer, 950, 93) != 0xffd488)
    {
        ++phase;
        click(962, 93);
    }
    else if (phase == 10 && pixel(renderer, 950, 93) == 0xffd488)
    {
        ++phase;
        click(861, 220);
    }
    else if (phase == 11 && record_source("CourseEditor.txt"))
    {
        ++phase;
        puts("PASS AS3 followed Steps.as3 in the course and opened the installed source as an editor draft");
        fflush(stdout);
        close_native_window(renderer);
    }
    else if (phase == 12 && pixel(renderer, 870, 52) == 0x293d53)
    {
        ++phase;
        click(630, 119);
    }
    if (phase != reported)
    {
        reported = phase;
        fprintf(stderr, "AS3 course link replay step %d\n", phase);
    }
    present(renderer);
}

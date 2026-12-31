/* Copyright (c) 2026 bhgv
 * EN: Measure repeat compilation and playback through the installed AS3 desktop.
 * RU: Измерять повторную сборку и запуск через установленную IDE на AS3.
 */
#define _GNU_SOURCE /* SDL interposition / Перехват SDL. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <time.h>

static int phase;                /* Next visible transition / следующий видимый переход. */
static int launched;             /* Guests already started / число запущенных роликов. */
static double submitted;         /* Command submission time, ms / время команды в мс. */
static double requested_output;  /* Latest copy request, ms / время запроса копирования в мс. */
static int stopped_row;          /* Ordinary source execution marker / метка строки обычного исходника. */


/* EN: Find a debugger color in the ordinary editor's source gutter, excluding the movie panes.
 * RU: Найти цвет отладчика в колонке обычного редактора вне окон ролика. */
static int gutter_row(SDL_Renderer *renderer, unsigned color)
{
    enum { Width = 27, Height = 200 };
    const SDL_Rect region = {264, 33, Width, Height};
    unsigned char data[Width * Height * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, data, Width * 3) != 0)
    {
        return 0;
    }
    for (int row = 0; row < Height; ++row)
    {
        for (int column = 0; column < Width; ++column)
        {
            const unsigned char *p = data + (row * Width + column) * 3;
            if (((unsigned)p[0] << 16 | (unsigned)p[1] << 8 | p[2]) == color)
            {
                return region.y + row;
            }
        }
    }
    return 0;
}


/* EN: Return monotonic milliseconds for an input-to-output sample.
 * RU: Вернуть монотонное время в мс для замера от команды до вывода. */
static double milliseconds(void)
{
    struct timespec value;
    if (clock_gettime(CLOCK_MONOTONIC, &value) != 0)
    {
        perror("clock_gettime");
        exit(2);
    }
    return value.tv_sec * 1000.0 + value.tv_nsec / 1000000.0;
}


/* EN: Read the exact trace through the desktop's existing clipboard command.
 * RU: Прочитать точный trace штатной командой буфера обмена IDE. */
static int copied_output(SDL_Renderer *renderer, const char *expected)
{
    char *text = SDL_GetClipboardText();
    const int matched = requested_output > 0 && text && strcmp(text, expected) == 0;
    SDL_free(text);
    const double now = milliseconds();
    if (!matched && now - requested_output >= 180 && copy_movie_output(renderer))
    {
        requested_output = now;
    }
    return matched;
}


/* EN: Drive each action after the previous visible result. Debug stops at a
 * new source position after Step, then the live stopped guest is retired.
 * RU: Выполнить каждое действие после видимого результата предыдущего.
 * В Debug сделать шаг и закрыть гостя на новой остановке.
 */
static void advance_launch(SDL_Renderer *renderer, int debug, int avm1, int editor_bar)
{
    const int source = pixel(renderer, 267, 40) == 0xfff3cf;
    const unsigned stop = phase >= 2 ? movie_stop_stamp(renderer) : 0;
    switch (phase)
    {
    case 0:
        if (!source)
        {
            return;
        }
        if (debug)
        {
            submitted = milliseconds();
            if (editor_bar) click(205, 248);
            else chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
            phase = 2;
            return;
        }
        click(965, 125);
        break;
    case 1:
        if (pixel(renderer, 938, 125) != 0x252b2e)
        {
            return;
        }
        submitted = milliseconds();
        click(786, 157);
        break;
    case 2:
        if (debug)
        {
            if (!stop)
            {
                return;
            }
            printf("PASS launch %d stopped at entry in %.1f ms\n", launched + 1, milliseconds() - submitted);
            click(332, 22);
            phase = 5;
            fflush(stdout);
            return;
        }
        if ((!avm1 && pixel(renderer, 227, 140) != 0x24b892) ||
            !copied_output(renderer, avm1 ? "42\n" : "movie launch fixture\n"))
        {
            return;
        }
        printf("PASS launch %d presented guest output in %.1f ms\n", launched + 1, milliseconds() - submitted);
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        phase = 4;
        fflush(stdout);
        return;
    case 3:
    {
        const int row = gutter_row(renderer, 0x785210);
        if (!row || row == stopped_row)
        {
            return;
        }
        printf("PASS launch %d reached a new stop after Step\n", launched + 1);
        if (editor_bar) click(345, 248);
        else chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        break;
    }
    case 4:
        if (stop || pixel(renderer, 227, 140) == 0x24b892 || (debug && gutter_row(renderer, 0x785210)))
        {
            return;
        }
        requested_output = 0;
        if (++launched == 2)
        {
            if (debug && editor_bar)
            {
                puts("PASS ordinary editor Debug, Into and Stop controlled two guest launches");
                fflush(stdout);
            }
            close_native_window(renderer);
            ++phase;
        }
        else
        {
            click(332, 22);
            phase = 0;
        }
        return;
    case 5:
    {
        const int row = gutter_row(renderer, 0x785210);
        if (!row)
        {
            return;
        }
        click(310, row + 3);
        chord(SDLK_F9, SDL_SCANCODE_F9, KMOD_NONE);
        break;
    }
    case 6:
        if (!gutter_row(renderer, 0xc92e42))
        {
            return;
        }
        printf("PASS launch %d confirmed a breakpoint in the ordinary editor\n", launched + 1);
        chord(SDLK_F9, SDL_SCANCODE_F9, KMOD_NONE);
        break;
    case 7:
        stopped_row = gutter_row(renderer, 0x785210);
        if (!stopped_row || gutter_row(renderer, 0xc92e42))
        {
            return;
        }
        if (editor_bar) click(205, 248);
        else chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        phase = 3;
        return;
    default:
        return;
    }
    fflush(stdout);
    ++phase;
}


/* EN: Observe the frame in the SDL owner immediately before presentation.
 * RU: Проверить кадр в потоке SDL непосредственно перед выводом. */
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
    advance_launch(renderer, getenv("FVM_REPLAY_MOVIE_DEBUG") != NULL,
                   getenv("FVM_REPLAY_MOVIE_AVM1") != NULL,
                   getenv("FVM_REPLAY_MOVIE_EDITOR_BAR") != NULL);
    present(renderer);
}

/* Copyright (c) 2026 bhgv
 * EN: Replay a bound AS2 Watch and breakpoint visit or an AS3 scene diagnostic.
 * RU: Проверить Watch и переход к точке AS2 либо ошибку компиляции сцены AS3.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

/* EN: Recognize the visible owner receipt in a bounded area.
 * RU: Найти видимое подтверждение владельца в ограниченной области. */
static int has_color(SDL_Renderer *renderer, SDL_Rect area, unsigned int expected)
{
    size_t size = (size_t)area.w * area.h * 3;
    unsigned char *pixels = malloc(size);
    int found = 0;
    if (pixels && !SDL_RenderReadPixels(renderer, &area, SDL_PIXELFORMAT_RGB24, pixels, area.w * 3))
    {
        for (size_t at = 0; at < size; at += 3)
        {
            unsigned int value = ((unsigned int)pixels[at] << 16) |
                ((unsigned int)pixels[at + 1] << 8) | pixels[at + 2];
            if (value == expected)
            {
                found = 1;
                break;
            }
        }
    }
    free(pixels);
    return found;
}

/* EN: Test a scene whose closed root frame contains an authored syntax error.
 * RU: Проверить сцену с синтаксической ошибкой в закрытом исходнике кадра. */
static int build_diagnostic(SDL_Renderer *renderer, int phase)
{
    if (phase == 0 && pixel(renderer, 226, 144) == 0xe04444)
    {
        click(965, 92);
    }
    else if (phase == 1 && pixel(renderer, 938, 93) == 0x252b2e)
    {
        click(849, 125);
    }
    else if (phase == 2 && has_color(renderer, (SDL_Rect){85, 30, 845, 520}, 0xbf391e))
    {
        puts("PASS source for failed scene opened with the painted diagnostic");
        close_native_window(renderer);
    }
    else
    {
        return 0;
    }
    return 1;
}

/* EN: Pin a dotted name through the editor menu and use an acknowledged point to reopen its line.
 * RU: Закрепить составное имя из меню редактора и открыть строку подтверждённой точки. */
static int watch_and_points(SDL_Renderer *renderer, int phase)
{
    int x, y;
    if (phase == 0 && pixel(renderer, 226, 144) == 0xe04444)
    {
        click(112, 54);
    }
    else if (phase == 1 && pixel(renderer, 102, 48) == 0xaed4f2)
    {
        context_click(226, 144);
    }
    else if (phase == 2 && pixel(renderer, 228, 145) == 0x293d53)
    {
        click(247, 190);
    }
    else if (phase == 3 && pixel(renderer, 300, 392) == 0x6ba3be && pixel(renderer, 289, 418) == 0xf2f3f1)
    {
        click(337, 418);
        type_text("this._rotation = 75;");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("trace(this._rotation);");
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 4 && movie_stop_stamp(renderer))
    {
        click(139, 394);
    }
    else if (phase == 5)
    {
        context_click(351, 421);
    }
    else if (phase == 6 && has_color(renderer, (SDL_Rect){295, 418, 180, 158}, 0x293d53))
    {
        click(365, 566);
    }
    else if (phase == 7)
    {
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 8)
    {
        char *data = SDL_GetClipboardText();
        int pinned = data && strstr(data, "Clip_2 AS2.as2") && strstr(data, "this._rotation]\n= 0");
        SDL_free(data);
        if (!pinned)
        {
            return 0;
        }
        puts("PASS bound script right click pinned exact name");
        chord(SDLK_F9, SDL_SCANCODE_F9, KMOD_NONE);
    }
    else if (phase == 9 && has_color(renderer, (SDL_Rect){539, 468, 216, 51}, 0x335144))
    {
        click(812, 490);
    }
    else if (phase == 10 && has_color(renderer, (SDL_Rect){475, 219, 375, 42}, 0x233d48))
    {
        click(630, 232);
    }
    else if (phase == 11 && title(renderer, 0x212f3d, &x, &y))
    {
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 12)
    {
        char *data = SDL_GetClipboardText();
        int jumped = data && !strcmp(data, "this._rotation = 75;");
        SDL_free(data);
        if (!jumped)
        {
            return 0;
        }
        puts("PASS listed breakpoint reopened its exact source line");
        close_native_window(renderer);
    }
    else if (phase == 13 && pixel(renderer, 870, 52) == 0x293d53)
    {
        click(630, 119);
    }
    else
    {
        return 0;
    }
    return 1;
}

/* EN: Open both authoring views from the visible Scene menu.
 * RU: Открыть обе вкладки авторинга из видимого меню сцены. */
static int scene_tools(SDL_Renderer *renderer, int phase)
{
    if (phase == 0 && pixel(renderer, 226, 144) == 0xe04444)
    {
        click(968, 316);
    }
    else if (phase == 1 && pixel(renderer, 938, 316) == 0x252b2e)
    {
        click(848, 317);
    }
    else if (phase == 2 && pixel(renderer, 650, 51) == 0xffcb71 && pixel(renderer, 523, 59) == 0x324b61)
    {
        puts("PASS right shelf opened the scene timeline");
        click(965, 316);
    }
    else if (phase == 3 && pixel(renderer, 938, 316) == 0x252b2e)
    {
        click(900, 317);
    }
    else if (phase == 4 && pixel(renderer, 749, 51) == 0xffcb71)
    {
        puts("PASS right shelf opened the MovieClip library");
        close_native_window(renderer);
    }
    else
    {
        return 0;
    }
    return 1;
}

/* EN: Advance the probe only on the owning SDL renderer thread.
 * RU: Продолжить проверку только на потоке владельца SDL-растера. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    const char *scenario = getenv("FVM_REPLAY_WORKBENCH");
    int advanced;
    if (scenario && !strcmp(scenario, "diagnostic"))
    {
        advanced = build_diagnostic(renderer, phase);
    }
    else if (scenario && !strcmp(scenario, "scene"))
    {
        advanced = scene_tools(renderer, phase);
    }
    else
    {
        advanced = watch_and_points(renderer, phase);
    }
    if (advanced)
    {
        fprintf(stderr, "AS3 workbench phase %d\n", phase++);
        fflush(stdout);
    }
    present(renderer);
}

/* Copyright (c) 2026 bhgv
 * EN: Check caret and indentation through the installed editor's native SDL input.
 * RU: Проверить курсор и отступы штатными событиями SDL установленного редактора.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Request native redraws while waiting for clipboard or disk confirmation.
 * RU: Запрашивать нативную перерисовку до подтверждения буфера или записи. */
static Uint32 SDLCALL expose(Uint32 delay, void *window)
{
    SDL_Event event = {0};
    event.type = SDL_WINDOWEVENT;
    event.window.event = SDL_WINDOWEVENT_EXPOSED;
    event.window.windowID = *(Uint32 *)window;
    post(&event);
    return delay;
}


/* EN: Copy through the editor, then compare the exact UTF-8 bytes in SDL.
 * RU: Скопировать через редактор, затем сравнить точные байты UTF-8 в SDL. */
static void copy(void)
{
    SDL_SetClipboardText("");
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Check the result of the last copy without changing the selection.
 * RU: Проверить результат последнего копирования без изменения выделения. */
static int copied(const char *expected)
{
    char *value = SDL_GetClipboardText();
    int exact = value && !strcmp(value, expected);
    SDL_free(value);
    return exact;
}


/* EN: Wait for Ctrl+S to write the exact draft through the installed owner.
 * RU: Дождаться записи точного черновика по Ctrl+S через штатного владельца. */
static int saved(const char *last)
{
    char expected[96];
    const int length = snprintf(expected, sizeof(expected), "    ab🚀cd\n  x\n    12345678\n        %s", last);
    const char *path = getenv("EDITOR_KEYS_FILE");
    FILE *file = path ? fopen(path, "rb") : NULL;
    char actual[sizeof(expected)];
    if (!file)
    {
        return 0;
    }
    size_t size = fread(actual, 1, sizeof(actual), file);
    fclose(file);
    return length > 0 && size == (size_t)length && !memcmp(actual, expected, size);
}


/* EN: Observe the change from the search prompt to the replacement prompt.
 * RU: Увидеть переход от диалога поиска к диалогу замены. */
static unsigned title_stamp(SDL_Renderer *renderer)
{
    const SDL_Rect region = {261, 153, 182, 22};
    unsigned char bytes[182 * 22 * 3];
    unsigned stamp = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, bytes, 182 * 3) == 0)
    {
        for (size_t index = 0; index < sizeof(bytes); ++index)
        {
            stamp = 31 * stamp + bytes[index];
        }
    }
    return stamp;
}


/* EN: Verify physical-key routing at each transition before sending the next one.
 * RU: Проверить маршрутизацию клавиш перед отправкой следующего перехода. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static SDL_TimerID timer;
    static Uint32 window;
    static int reported = -1;
    static Uint32 request_after;
    static unsigned search_prompt;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    present(renderer);
    if (reported != phase)
    {
        fprintf(stderr, "editor keys phase %d\n", phase);
        reported = phase;
    }
    const int dialog = pixel(renderer, 660, 283) == 0x293d53;
    if (phase == 0 && (source_visible(renderer, 115, 23) || source_visible(renderer, 300, 23)))
    {
        window = SDL_GetWindowID(SDL_RenderGetWindow(renderer));
        timer = SDL_AddTimer(130, expose, &window);
        if (!timer)
        {
            exit(2);
        }
        phase++;
        click(344, 54);
        chord(SDLK_HOME, SDL_SCANCODE_HOME, KMOD_CTRL);
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_SHIFT);
        copy();
    }
    else if (phase == 1 && copied("    ab🚀cd"))
    {
        phase++;
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_NONE);
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_SHIFT);
        copy();
    }
    else if (phase == 2 && copied("678"))
    {
        phase++;
        chord(SDLK_UP, SDL_SCANCODE_UP, KMOD_NONE);
        chord(SDLK_HOME, SDL_SCANCODE_HOME, KMOD_NONE);
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_SHIFT);
        copy();
    }
    else if (phase == 3 && copied("  x"))
    {
        phase++;
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_CTRL);
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        chord(SDLK_TAB, SDL_SCANCODE_TAB, KMOD_NONE);
        SDL_SetClipboardText("paste");
        chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
        chord(SDLK_HOME, SDL_SCANCODE_HOME, KMOD_NONE);
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_SHIFT);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 4 && copied("        paste"))
    {
        phase++;
        chord(SDLK_x, SDL_SCANCODE_X, KMOD_CTRL);
        chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    }
    else if (phase == 5 && saved("paste"))
    {
        phase++;
        SDL_SetClipboardText("");
        request_after = SDL_GetTicks() + 300;
    }
    else if (phase == 6 && dialog)
    {
        phase++;
        select_all();
        type_text("paste");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
    }
    else if (phase == 6 && SDL_TICKS_PASSED(SDL_GetTicks(), request_after))
    {
        request_after = SDL_GetTicks() + 750;
        chord(SDLK_f, SDL_SCANCODE_F, KMOD_CTRL);
    }
    else if (phase == 7 && !dialog)
    {
        if (copied("paste"))
        {
            phase++;
            chord(SDLK_h, SDL_SCANCODE_H, KMOD_CTRL);
        }
        else
        {
            copy();
        }
    }
    else if (phase == 8 && dialog)
    {
        phase++;
        search_prompt = title_stamp(renderer);
        select_all();
        type_text("paste");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
    }
    else if (phase == 9 && dialog && title_stamp(renderer) != search_prompt)
    {
        phase++;
        select_all();
        type_text("fixed");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
    }
    else if (phase == 10 && !dialog)
    {
        phase++;
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    }
    else if (phase == 11 && saved("fixed"))
    {
        phase++;
        request_after = SDL_GetTicks() + 300;
    }
    else if (phase == 12 && dialog)
    {
        phase++;
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
    }
    else if (phase == 12 && SDL_TICKS_PASSED(SDL_GetTicks(), request_after))
    {
        request_after = SDL_GetTicks() + 750;
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
    }
    else if (phase == 13 && !dialog)
    {
        phase++;
        puts("PASS AS3 editor caret, spaces, clipboard and save");
        fflush(stdout);
        SDL_RemoveTimer(timer);
        close_native_window(renderer);
    }
}

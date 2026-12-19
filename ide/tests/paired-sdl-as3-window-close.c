/* Copyright (c) 2026 bhgv
 * EN: Drive an OS close while a file field is open or an editor draft is dirty.
 * RU: Закрыть окно средствами ОС при открытом диалоге или несохранённой правке.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

static int step;

static void native_close(SDL_Renderer *renderer)
{
    SDL_Window *window = SDL_RenderGetWindow(renderer);
    SDL_Event event = {0};
    event.type = SDL_WINDOWEVENT;
    event.window.event = SDL_WINDOWEVENT_CLOSE;
    event.window.windowID = SDL_GetWindowID(window);
    post(&event);
}

static void file_dialog(SDL_Renderer *renderer)
{
    int x, y;
    switch (step)
    {
    case 0:
        if (!title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        click(25, 61);
        break;
    case 1:
        if (pixel(renderer, 85, 61) != 0x30445b) { return; }
        click(110, 63);
        break;
    case 2:
        if (pixel(renderer, 660, 283) != 0x293d53) { return; }
        puts("PASS native close arrived while the file field was open");
        native_close(renderer);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}

static void dirty_source(SDL_Renderer *renderer)
{
    int x, y;
    const unsigned int confirmation = pixel(renderer, 870, 52);
    switch (step)
    {
    case 0:
        if (!title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        click(x + 54, y + 31);
        select_all();
        type_text("trace(999);");
        native_close(renderer);
        break;
    case 1:
        if (confirmation != 0x293d53) { return; }
        click(775, 119);
        break;
    case 2:
        if (confirmation == 0x293d53) { return; }
        native_close(renderer);
        break;
    case 3:
        if (confirmation != 0x293d53) { return; }
        puts("PASS native close preserved the dirty draft after Cancel and asked before discarding");
        click(630, 119);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}

void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *);
    if (present_real == NULL)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (present_real == NULL) { exit(2); }
    }
    if (getenv("FVM_CLOSE_DIRTY_SOURCE") != NULL)
    {
        dirty_source(renderer);
    }
    else
    {
        file_dialog(renderer);
    }
    present_real(renderer);
}

/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 desktop's local Dis debugger through native SDL input.
 * RU: Управлять локальным отладчиком Dis в AS3 через штатный ввод SDL.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>
#include "paired-sdl-as3-inspector.inc"

static int step;            /* Number of admitted replay transitions. */
static uint32_t first_stop;  /* Raster fingerprint of the original debugger location. */
static uint32_t second_stop; /* Raster fingerprint after stepping. */


/* EN: Read the status label while the attached Dis program has a retained stop.
 * RU: Прочитать состояние отладчика, пока программа Dis удерживается на остановке. */
static uint32_t stopped_location(SDL_Renderer *renderer)
{
    enum { Width = 324, Height = 25 };
    const SDL_Rect region = {660, 7, Width, Height};
    unsigned char pixels[Width * Height * 3];
    uint32_t location = 0;
    if (pixel(renderer, getenv("FVM_REPLAY_DIS_DIRECT_SOURCE") == NULL ? 978 : 700, 15) != 0x395769 ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); ++byte)
    {
        location = 31 * location + pixels[byte];
    }
    return location;
}


/* EN: Locate a row of compact source buttons inside the document by its bevels.
 * RU: Найти ряд компактных кнопок исходника внутри документа по их рамкам. */
static int editor_button(SDL_Renderer *renderer, int count, int wanted)
{
    enum { W = 820, H = 530 };
    static unsigned char pixels[W * H * 3];
    SDL_Rect area = {80, 65, W, H};
    if (SDL_RenderReadPixels(renderer, &area, SDL_PIXELFORMAT_RGB24, pixels, W * 3))
    {
        return 0;
    }
    for (int row = H - 16; row >= 0; --row)
    {
        int found = 0, last = -100, selected = 0;
        for (int col = 0; col < W;)
        {
            int begin = col;
            const unsigned char *p = pixels + (row * W + col) * 3;
            while (col < W && p[0] == 0x60 && p[1] == 0x7a && p[2] == 0x8d)
            {
                ++col;
                p += 3;
            }
            const unsigned char *inside = pixels + ((row + 4) * W + (col > begin ? col - 4 : begin)) * 3;
            if (col - begin >= 28 && col - begin <= 70 &&
                ((inside[0] == 0x30 && inside[1] == 0x44 && inside[2] == 0x5b) ||
                 (inside[0] == 0x40 && inside[1] == 0x5e && inside[2] == 0x78)))
            {
                if (begin - last != 3)
                {
                    found = 0;
                }
                if (found++ == wanted)
                {
                    selected = area.x + (begin + col) / 2;
                }
                if (found == count)
                {
                    click(selected, area.y + row + 7);
                    return 1;
                }
                last = col;
            }
            if (col == begin) ++col;
        }
    }
    return 0;
}


/* EN: Start a directly opened ordinary editor and use only its real footer
 * to start, step, expose Watch and stop. No dependency on Files menu layout.
 * RU: Запустить напрямую открытый редактор, выполнить шаг, Watch и Stop
 * его кнопками. Независимо от расстановки меню Files. */
static void advance_editor(SDL_Renderer *renderer)
{
    uint32_t location = stopped_location(renderer);
    switch (step)
    {
    case 0:
        if (!editor_button(renderer, 2, 1)) return;
        puts("PASS AS3 clicked Debug in the ordinary source editor");
        break;
    case 1:
        if (!location || !editor_button(renderer, 5, 1)) return;
        first_stop = location;
        puts("PASS AS3 started a local Dis task and reached a retained stop");
        puts("PASS AS3 clicked Step Into in the ordinary source editor");
        break;
    case 2:
        if (!location || location == first_stop || !editor_button(renderer, 5, 4)) return;
        puts("PASS AS3 stepped to a new Dis location");
        break;
    case 3:
        if (pixel(renderer, 805, 72) != 0x506178) return;
        puts("PASS AS3 opened Watch from the ordinary source editor");
        chord(SDLK_F12, SDL_SCANCODE_F12, KMOD_CTRL);
        break;
    case 4:
        if (pixel(renderer, 805, 72) == 0x506178 || !editor_button(renderer, 5, 3)) return;
        break;
    case 5:
        if (location || pixel(renderer, 700, 15) == 0x335144) return;
        puts("PASS AS3 stopped the attached Dis debugger");
        close_native_window(renderer);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN: Advance only after a new scene or debugger location is visible in the back buffer.
 * RU: Продолжить только после отрисовки новой сцены или позиции отладчика. */
static void advance(SDL_Renderer *renderer)
{
    int x, y;
    uint32_t location;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 13, 61) != 0x30445b)
        {
            return;
        }
        click(25, 61);
        break;
    case 1:
        if (pixel(renderer, 85, 61) != 0x30445b || pixel(renderer, 225, 58) != 0x293d53)
        {
            return;
        }
        click(110, 63);
        break;
    case 2:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/probe.b", 0);
        break;
    case 3:
        if (!title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y))
        {
            return;
        }
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        break;
    case 4:
        first_stop = stopped_location(renderer);
        if (!first_stop)
        {
            return;
        }
        puts("PASS AS3 started a local Dis task and reached a retained stop");
        inspector_action(3, SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        break;
    case 5:
        location = stopped_location(renderer);
        if (!location || location == first_stop)
        {
            return;
        }
        second_stop = location;
        puts("PASS AS3 stepped to a new Dis location");
        if (!title(renderer, 0x4b657d, &x, &y))
        {
            return;
        }
        click(x + 24, y + 23);
        for (int line = 1; line < 8; ++line)
        {
            chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        }
        inspector_action(10, SDLK_F9, SDL_SCANCODE_F9, KMOD_CTRL);
        step = 9;
        return;
    case 9:
        if (pixel(renderer, 730, 295) != 0x32465b)
        {
            return;
        }
        type_text("count == 41");
        inspector_action(0, SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        break;
    case 10:
        if (pixel(renderer, 730, 295) == 0x32465b || !stopped_location(renderer))
        {
            return;
        }
        inspector_action(1, SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        break;
    case 11:
        location = stopped_location(renderer);
        if (!location || location == second_stop)
        {
            return;
        }
        puts("PASS AS3 continued to the conditional Dis breakpoint");
        second_stop = location;
        step = 5;
        inspector_action(5, SDLK_F5, SDL_SCANCODE_F5, KMOD_CTRL | KMOD_SHIFT);
        break;
    case 6:
        location = stopped_location(renderer);
        if (!location || location == first_stop || location == second_stop)
        {
            return;
        }
        puts("PASS AS3 restarted the local Dis task and reached a new retained stop");
        inspector_action(6, SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        break;
    case 7:
        if (stopped_location(renderer) || pixel(renderer, 978, 15) == 0x335144)
        {
            return;
        }
        puts("PASS AS3 stopped the attached Dis debugger");
        click(25, 61);
        break;
    case 8:
        if (pixel(renderer, 85, 187) != 0x30445b || pixel(renderer, 225, 58) != 0x293d53)
        {
            return;
        }
        click(110, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


#include "paired-sdl-as3-dis-watch.inc"
#include "paired-sdl-as3-dis-pages.inc"


/* EN: Replay against the real back buffer immediately before SDL presents it.
 * RU: Выполнить сценарий по реальному буферу перед показом SDL. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *);
    if (!present_real)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (!present_real)
        {
            exit(2);
        }
    }
    const char *scenario = getenv("FVM_PAIRED_TEST_DIS_WATCH");
    void (*replay)(SDL_Renderer *) = advance;
    if (scenario)
    {
        replay = strcmp(scenario, "pages") == 0 ? page_watch : edit_watch;
    }
    if (getenv("FVM_REPLAY_EDITOR_DEBUG_BAR") != NULL) replay = advance_editor;
    replay(renderer);
    present_real(renderer);
}

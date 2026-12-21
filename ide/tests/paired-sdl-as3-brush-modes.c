/* Copyright (c) 2026 bhgv
 * EN: Check Fills and Behind on the live stroke, fitted outline and saved document.
 * RU: Проверить Fills и Behind на живом следе, готовом контуре и в сохранённом документе.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>

enum { FromX = 184, ToX = 365, TrackY = 162 };
static int behind; /* EN/RU: Exercise Behind instead of Fills / проверить Behind вместо Fills. */


/* EN: Post one pointer sample at x, retaining button capture through the protected region.
 * RU: Передать один отсчёт x с удержанием захвата указателя над защитой. */
static void brush_pointer(Uint32 type, int x)
{
    SDL_Event event = {0};
    event.type = type;
    if (type == SDL_MOUSEMOTION)
    {
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x;
        event.motion.y = TrackY;
    }
    else
    {
        event.button.button = SDL_BUTTON_LEFT;
        event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
        event.button.x = x;
        event.button.y = TrackY;
    }
    post(&event);
}


/* EN: Start the stroke only once the harness confirms Dis is stopped.
 * RU: Начать мазок только после подтверждения остановки Dis. */
static Uint32 SDLCALL draw_with_dis_stopped(Uint32 delay, void *data)
{
    (void)data;
    if (access("dis-paused", F_OK))
    {
        return delay;
    }
    brush_pointer(SDL_MOUSEBUTTONDOWN, FromX);
    brush_pointer(SDL_MOUSEMOTION, 240);
    brush_pointer(SDL_MOUSEMOTION, 312);
    brush_pointer(SDL_MOUSEMOTION, ToX);
    return 0;
}


/* EN: Request Undo after the released straight stroke has had time to fit.
 * RU: Запросить Undo после расчёта отпущенного прямого мазка. */
static Uint32 SDLCALL undo_after_fit(Uint32 delay, void *data)
{
    (void)delay;
    (void)data;
    chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    return 0;
}


/* EN: Save the fitted path after the document service resumes. Check before closing.
 * RU: Сохранить готовый контур после возобновления службы документа и проверить перед закрытием. */
static Uint32 SDLCALL save_with_dis_running(Uint32 delay, void *data)
{
    char text[8192];
    size_t bytes;
    FILE *file = NULL;
    if (access("dis-resumed", F_OK))
    {
        return delay;
    }
    file = fopen("Scene.svg", "r");
    if (file != NULL)
    {
        bytes = fread(text, 1, sizeof(text) - 1, file);
        fclose(file);
        text[bytes] = '\0';
        if (strstr(text, "fill=\"#245ac4\" stroke=\"none\""))
        {
            SDL_Event event = {0};
            event.type = SDL_WINDOWEVENT;
            event.window.event = SDL_WINDOWEVENT_CLOSE;
            event.window.windowID = *(const Uint32 *)data;
            post(&event);
            return 0;
        }
    }
    chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    return delay;
}


/* EN: Compare both sides and the two protected sample positions on the rendered canvas.
 * RU: Сравнить края и два проверяемых отсчёта защищённого участка холста. */
static int protected_track(SDL_Renderer *renderer)
{
    const unsigned left = pixel(renderer, 189, TrackY);
    const unsigned right = pixel(renderer, 355, TrackY);
    const unsigned fill = pixel(renderer, 240, TrackY);
    return (left & 255) > 160 && (left >> 16) < 70 &&
           (right & 255) > 160 && (right >> 16) < 70 &&
           pixel(renderer, 273, TrackY) == 0xb63245 &&
           (behind ? fill == 0xe18437 : (fill & 255) > 160 && (fill >> 16) < 70);
}


/* EN: Track the label pixels so the test waits for the selected mode to be adopted.
 * RU: Сравнить пиксели подписи для ожидания принятия выбранного режима. */
static Uint32 mode_label(SDL_Renderer *renderer)
{
    const SDL_Rect region = {254, 53, 65, 16};
    unsigned char pixels[65 * 16 * 3];
    Uint32 value = 0;
    if (!SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, region.w * 3))
    {
        for (size_t i = 0; i < sizeof(pixels); i++)
        {
            value = value * 31 + pixels[i];
        }
    }
    return value;
}


/* EN: Follow the real mode selector, then verify protection during motion and after fitting.
 * RU: Выбрать режим штатным меню, проверить защиту во время движения и после расчёта. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static Uint32 window_id;
    static Uint32 normal;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        const char *mode = getenv("FVM_REPLAY_BRUSH_MODE");
        behind = mode != NULL && !strcmp(mode, "behind");
    }
    if (!phase && pixel(renderer, 240, 138) == 0xe18437 &&
        pixel(renderer, 330, 54) == 0xe2ebf6)
    {
        ++phase;
        normal = mode_label(renderer);
        click(327, 59);
    }
    else if (phase == 1 && pixel(renderer, 330, 99) == 0xf2f5fa)
    {
        ++phase;
        click(327, behind ? 118 : 99);
    }
    else if (phase == 2 && pixel(renderer, 330, 99) != 0xf2f5fa && mode_label(renderer) != normal &&
             pixel(renderer, 273, TrackY) == 0xb63245)
    {
        ++phase;
        FILE *marker = fopen("table-ready", "w");
        if (!marker || fclose(marker) || !SDL_AddTimer(10, draw_with_dis_stopped, NULL))
        {
            exit(2);
        }
    }
    else if (phase == 3 && protected_track(renderer))
    {
        ++phase;
        puts("PASS AS3 protected the stroke while the pointer was down");
        fflush(stdout);
        brush_pointer(SDL_MOUSEBUTTONUP, ToX);
        click(112, 54);
    }
    else if (phase == 4 && pixel(renderer, 102, 48) == 0xaed4f2 && protected_track(renderer))
    {
        ++phase;
        if (!SDL_AddTimer(1250, undo_after_fit, NULL))
        {
            exit(2);
        }
    }
    else if (phase == 5 && pixel(renderer, 189, TrackY) == 0xffffff &&
             pixel(renderer, 355, TrackY) == 0xffffff)
    {
        ++phase;
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
    }
    else if (phase == 6 && protected_track(renderer))
    {
        ++phase;
        puts("PASS AS3 kept the fitted outline clipped with Dis stopped");
        fflush(stdout);
        FILE *marker = fopen("table-shifted", "w");
        if (!marker || fclose(marker))
        {
            exit(2);
        }
        window_id = SDL_GetWindowID(SDL_RenderGetWindow(renderer));
        if (!SDL_AddTimer(250, save_with_dis_running, &window_id))
        {
            exit(2);
        }
    }
    present(renderer);
}

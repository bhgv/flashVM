/* Copyright (c) 2026 bhgv
 * EN: Drive an SVG context menu using the real SDL mouse and touch event paths.
 * RU: Открыть меню SVG через штатные события мыши и касания SDL.
 */
#define _GNU_SOURCE /* Fixture resolves the next SDL_RenderPresent. */
#include <SDL.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIDTH 960         /* Fixture desktop width in pixels. */
#define HEIGHT 640        /* Fixture desktop height in pixels. */
#define RED 0xe04444      /* Color of the named rectangle. */
#define HOLD_MS 500       /* Minimum elapsed time for a long tap. */
#define TAP_INTERVAL 125  /* Gap in milliseconds between native taps. */
#define WAIT_TARGET 25    /* Milliseconds between fixture coordinate checks. */
#define DRAG_INTERVAL 16  /* Interval between independently queued drag events. */
#define DRAG_STEPS 16     /* Motion count, separate from render cadence. */

static int phase;         /* Await artwork, await menu, or finish. */
static int x, y;          /* The selected rectangle's context point. */
static Uint32 start;      /* Time the held contact was queued. */
static int tap_x, tap_y;  /* Displayed library row supplied by the AS observer. */
static int title_x, title_y; /* Root coordinates of the displayed code window header. */
static int drag_step;        /* Timer-local index into the title drag. */


/* EN: Fail if SDL discards a copied input event.
 * RU: Завершить тест, если SDL отбросит скопированное событие. */
static void post(SDL_Event *event)
{
    if (SDL_PushEvent(event) != 1)
    {
        fprintf(stderr, "MovieClip SDL fixture: %s\n", SDL_GetError());
        exit(2);
    }
}


/* EN: Queue a mouse transition at (px, py) using the specified SDL button.
 * RU: Передать переход указанной кнопки SDL в точке (px, py). */
static void mouse(Uint32 type, unsigned button, int px, int py)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = type;
    event.button.button = button;
    event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
    event.button.x = px;
    event.button.y = py;
    post(&event);
}


/* EN: Queue a normalized SDL finger coordinate in the fixed-size fixture.
 * RU: Передать нормализованные координаты пальца в тестовом окне фиксированного размера. */
static void touch(Uint32 type, int px, int py)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = type;
    event.tfinger.touchId = 901;
    event.tfinger.fingerId = 1;
    event.tfinger.x = ((float)px + 0.25f) / WIDTH;
    event.tfinger.y = ((float)py + 0.25f) / HEIGHT;
    post(&event);
}


/* EN: Post real SDL contacts after the observer publishes the displayed hit point.
 * RU: Отправить контакты SDL после публикации координат отображаемой записи. */
static Uint32 SDLCALL library_taps(Uint32 interval, void *data)
{
    FILE *target;
    int ready;
    (void)data;
    if (interval == WAIT_TARGET)
    {
        target = fopen("library-tap.txt", "r");
        if (!target)
        {
            return WAIT_TARGET;
        }
        ready = fscanf(target, "%d%d", &tap_x, &tap_y) == 2;
        fclose(target);
        if (!ready)
        {
            return WAIT_TARGET;
        }
    }
    touch(SDL_FINGERDOWN, tap_x, tap_y);
    touch(SDL_FINGERUP, tap_x, tap_y);
    if (interval == WAIT_TARGET)
    {
        return TAP_INTERVAL;
    }
    puts("PASS SDL delivered a double tap to the displayed library row");
    return 0;
}


/* EN: Move the exact floating code window with real SDL samples and a final release.
 * RU: Переместить окно кода через реальные отсчёты SDL с заключительным отпусканием. */
static Uint32 SDLCALL code_drag(Uint32 interval, void *data)
{
    (void)interval;
    (void)data;
    if (!drag_step)
    {
        FILE *target = fopen("clip-drag.txt", "r");
        if (!target)
        {
            return WAIT_TARGET;
        }
        int ready = fscanf(target, "%d%d", &title_x, &title_y) == 2;
        fclose(target);
        if (!ready)
        {
            return WAIT_TARGET;
        }
        mouse(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, title_x, title_y);
    }
    else if (drag_step <= DRAG_STEPS)
    {
        SDL_Event event;
        memset(&event, 0, sizeof(event));
        event.type = SDL_MOUSEMOTION;
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = title_x + 5 * drag_step;
        event.motion.y = title_y + 3 * drag_step;
        post(&event);
    }
    else
    {
        mouse(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, title_x + 80, title_y + 48);
        return 0;
    }
    ++drag_step;
    return DRAG_INTERVAL;
}


/* EN: Return one RGB pixel from the current renderer-owned frame.
 * RU: Вернуть пиксель RGB текущего кадра, принадлежащего рендереру. */
static unsigned pixel(SDL_Renderer *renderer, int px, int py)
{
    SDL_Rect point = {px, py, 1, 1};
    unsigned char rgb[3];
    if (SDL_RenderReadPixels(renderer, &point, SDL_PIXELFORMAT_RGB24, rgb, sizeof(rgb)) != 0)
    {
        fprintf(stderr, "MovieClip SDL pixels: %s\n", SDL_GetError());
        exit(2);
    }
    return ((unsigned)rgb[0] << 16) | ((unsigned)rgb[1] << 8) | rgb[2];
}


/* EN: Find a rectangle interior so the menu later obscures sampled red pixels.
 * RU: Найти внутреннюю точку прямоугольника, пиксели которой перекроет меню. */
static int target(SDL_Renderer *renderer)
{
    for (y = 120; y < 470; y += 4)
    {
        for (x = 120; x < 355; x += 4)
        {
            if (pixel(renderer, x, y) == RED && pixel(renderer, x + 20, y + 11) == RED &&
                pixel(renderer, x + 18, y + 16) == RED)
            {
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Right-click to open the code window, or hold and tap the grouping command.
 * RU: Правым щелчком открыть окно кода, удержанием и тапом выбрать группировку. */
static void inspect(SDL_Renderer *renderer, int finger)
{
    if (!phase && target(renderer))
    {
        if (finger)
        {
            start = SDL_GetTicks();
            touch(SDL_FINGERDOWN, x, y);
        }
        else
        {
            mouse(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_RIGHT, x, y);
            mouse(SDL_MOUSEBUTTONUP, SDL_BUTTON_RIGHT, x, y);
        }
        phase = 1;
    }
    else if (phase == 1 && (!finger || SDL_GetTicks() - start >= HOLD_MS) &&
        pixel(renderer, x + 20, y + 11) != RED && pixel(renderer, x + 18, y + 16) != RED)
    {
        if (finger)
        {
            touch(SDL_FINGERUP, x, y);
            touch(SDL_FINGERDOWN, x + 40, y + 35);
            touch(SDL_FINGERUP, x + 40, y + 35);
            if (!SDL_AddTimer(WAIT_TARGET, library_taps, NULL))
            {
                fprintf(stderr, "MovieClip SDL timer: %s\n", SDL_GetError());
                exit(2);
            }
            puts("PASS SDL long tap drew the MovieClip menu before release");
        }
        else
        {
            mouse(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, x + 40, y + 14);
            mouse(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, x + 40, y + 14);
            if (!SDL_AddTimer(WAIT_TARGET, code_drag, NULL))
            {
                fprintf(stderr, "MovieClip SDL drag timer: %s\n", SDL_GetError());
                exit(2);
            }
            puts("PASS SDL right click drew the MovieClip menu");
        }
        phase = 2;
    }
}


/* EN: Observe the actual raster and forward the borrowed renderer to SDL.
 * RU: Проверить настоящий кадр и передать заимствованный рендерер SDL. */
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
    if (phase < 2)
    {
        inspect(renderer, getenv("FVM_PAIRED_TEST_MOVIECLIP_TOUCH") != NULL);
    }
    present_real(renderer);
}

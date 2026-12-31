/* Copyright (c) 2026 bhgv
 * EN: Drive direct, blocked and resumed input through the real SDL queue.
 * RU: Прямой, блокированный и возобновлённый ввод через настоящую очередь SDL.
 */
#define _POSIX_C_SOURCE 200809L
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static Uint32 window_id; /* Real paired window. */
static unsigned phase; /* One injection per supervisor marker. */

SDL_Window *__real_SDL_CreateWindow(const char *, int, int, int, int, Uint32);
int __real_SDL_WaitEventTimeout(SDL_Event *, int);


/* EN: Observe the actual selected window, without creating an alternate UI.
 * RU: Наблюдать настоящее выбранное окно без создания другого UI. */
SDL_Window *__wrap_SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags)
{
    SDL_Window *window = __real_SDL_CreateWindow(title, x, y, w, h, flags);
    if (window)
    {
        window_id = SDL_GetWindowID(window);
    }
    return window;
}


/* EN: Fail if SDL rejects injected input.
 * RU: Ошибка при отказе SDL принять тестовый ввод. */
static void push(SDL_Event *event)
{
    if (SDL_PushEvent(event) != 1)
    {
        fprintf(stderr, "route probe: SDL push: %s\n", SDL_GetError());
        exit(1);
    }
}


/* EN: Produce real SDL key transitions.
 * RU: Сформировать настоящие переходы клавиш SDL. */
static void key(SDL_Keycode symbol, SDL_Scancode scan, int down)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = down ? SDL_KEYDOWN : SDL_KEYUP;
    event.key.windowID = window_id;
    event.key.keysym.sym = symbol;
    event.key.keysym.scancode = scan;
    event.key.state = down ? SDL_PRESSED : SDL_RELEASED;
    push(&event);
}


/* EN: Produce middle-button transitions independent of primary click.
 * RU: Сформировать переходы СКМ независимо от основного щелчка. */
static void button(int down)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    event.button.windowID = window_id;
    event.button.button = SDL_BUTTON_MIDDLE;
    event.button.x = 150;
    event.button.y = 80;
    push(&event);
}


/* EN: Exercise held and new native touch contacts (mouse emulation).
 * RU: Проверить удержанные и новые нативные касания (эмуляция мыши). */
static void touch(SDL_FingerID id, int down)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = down ? SDL_FINGERDOWN : SDL_FINGERUP;
    event.tfinger.windowID = window_id;
    event.tfinger.touchId = 1;
    event.tfinger.fingerId = id;
    event.tfinger.x = 0.4f;
    event.tfinger.y = 0.4f;
    event.tfinger.pressure = 1.0f;
    push(&event);
}


/* EN: Read supervisor marker filenames under the isolated test directory.
 * RU: Читать маркеры супервизора в изолированном тестовом каталоге. */
static int marker(const char *name)
{
    char path[4096];
    const char *root = getenv("FVM_ROUTE_PROBE_DIR");
    int n = root ? snprintf(path, sizeof(path), "%s/%s", root, name) : -1;
    return n >= 0 && (size_t)n < sizeof(path) && !access(path, F_OK);
}


/* EN: Inject into the regular event loop at supervisor-controlled phases.
 * RU: Подать в обычный цикл окна на фазах, заданных супервизором. */
int __wrap_SDL_WaitEventTimeout(SDL_Event *event, int timeout)
{
    if (window_id && phase == 0 && marker("inject-local1"))
    {
        SDL_Event focus;
        memset(&focus, 0, sizeof(focus));
        focus.type = SDL_WINDOWEVENT;
        focus.window.windowID = window_id;
        focus.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
        push(&focus);
        phase++;
        key(SDLK_l, SDL_SCANCODE_L, 1);
        button(1);
        touch(11, 1);
    }
    else if (window_id && phase == 1 && marker("inject-blocked"))
    {
        phase++;
        key(SDLK_x, SDL_SCANCODE_X, 1);
        key(SDLK_x, SDL_SCANCODE_X, 0);
        touch(99, 1);
        touch(99, 0);
        puts("PROBE SDL blocked input queued");
        fflush(stdout);
    }
    else if (window_id && phase == 2 && marker("inject-local2"))
    {
        phase++;
        key(SDLK_l, SDL_SCANCODE_L, 0);
        button(0);
        touch(11, 0);
        key(SDLK_n, SDL_SCANCODE_N, 1);
        key(SDLK_n, SDL_SCANCODE_N, 0);
        button(1);
        button(0);
        touch(22, 1);
        touch(22, 0);
    }
    /* EN: Bound the wait so filesystem markers wake this test even if idle.
     * RU: Ограничить ожидание, чтобы маркеры пробуждали и неактивный тест. */
    return __real_SDL_WaitEventTimeout(event, timeout < 0 || timeout > 20 ? 20 : timeout);
}

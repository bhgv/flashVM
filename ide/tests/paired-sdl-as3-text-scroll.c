/* Copyright (c) 2026 bhgv
 * EN: Drive AS3 text viewport gestures through the paired SDL player.
 * RU: Проверить прокрутку текста AS3 через парный плеер SDL.
 */
#define _GNU_SOURCE /* SDL interposition / Перехват SDL. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


/* EN: Report a frame that the runner can synchronize on.
 * RU: Сообщить сценарию о кадре для синхронизации. */
static void gate(const char *path)
{
    FILE *marker = fopen(path, "w");
    if (!marker || fclose(marker))
    {
        exit(2);
    }
}


/* EN: Send a fractional SDL wheel sample with no integer detents.
 * RU: Передать дробный отсчёт колеса SDL без целых делений. */
static void wheel(int x, int y, float delta)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEWHEEL;
    event.wheel.preciseY = delta;
    event.wheel.mouseX = x;
    event.wheel.mouseY = y;
    post(&event);
}


/* EN: Hold or release Shift in the native input stream around horizontal scroll.
 * RU: Удержать или отпустить Shift в нативном потоке вокруг горизонтальной прокрутки. */
static void shift(Uint32 edge)
{
    SDL_Event event = {0};
    event.type = edge;
    event.key.state = edge == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
    event.key.keysym.sym = SDLK_LSHIFT;
    event.key.keysym.scancode = SDL_SCANCODE_LSHIFT;
    event.key.keysym.mod = edge == SDL_KEYDOWN ? KMOD_LSHIFT : KMOD_NONE;
    post(&event);
}


/* EN: Replay separate half-detent samples at a point inside the source body.
 * RU: Воспроизвести отдельные отсчёты по полделения внутри области исходника. */
static void source_scroll(int horizontal)
{
    if (horizontal)
    {
        shift(SDL_KEYDOWN);
    }
    for (int sample = 0; sample < 12; ++sample)
    {
        wheel(345, 95, -0.5f);
    }
    if (horizontal)
    {
        shift(SDL_KEYUP);
    }
}


/* EN: Send a native pointer edge at the requested position.
 * RU: Передать нажатие или отпускание мыши в указанной точке. */
static void button(Uint32 edge, int x, int y)
{
    SDL_Event event = {0};
    event.type = edge;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = edge == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
}


/* EN: Wait for Dis to stop, then deliver small vertical steps over the source body.
 * RU: Дождаться остановки Dis и передать мелкие вертикальные шаги над исходником. */
static Uint32 SDLCALL start_scroll(Uint32 delay, void *unused)
{
    (void)unused;
    if (access("dis-paused", F_OK))
    {
        return delay;
    }
    source_scroll(0);
    return 0;
}


/* EN: Close through SDL after Dis can acknowledge the native quit.
 * RU: Закрыть окно через SDL, когда Dis сможет подтвердить выход. */
static Uint32 SDLCALL finish_scroll(Uint32 delay, void *window_id)
{
    SDL_Event event = {0};
    if (access("dis-resumed", F_OK))
    {
        return delay;
    }
    event.type = SDL_WINDOWEVENT;
    event.window.event = SDL_WINDOWEVENT_CLOSE;
    event.window.windowID = *(const Uint32 *)window_id;
    post(&event);
    return 0;
}


/* EN: Sample the left edge of the painted source viewport, excluding the caret.
 * RU: Снять отсчёт с левого края области исходника за пределами курсора. */
static unsigned body(SDL_Renderer *renderer)
{
    const SDL_Rect region = {314, 35, 44, 32};
    unsigned char pixels[44 * 32 * 3];
    unsigned hash = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 44 * 3) != 0)
    {
        exit(2);
    }
    for (size_t i = 0; i < sizeof(pixels); ++i)
    {
        hash = hash * 31 + pixels[i];
    }
    return hash;
}


/* EN: Find the first thumb pixel on the retained vertical rail.
 * RU: Найти первый пиксель бегунка на сохранённой вертикальной полосе. */
static int vertical_thumb(SDL_Renderer *renderer)
{
    for (int y = 33; y < 239; ++y)
    {
        if (pixel(renderer, 456, y) == 0x86a0a8)
        {
            return y;
        }
    }
    return 0;
}


/* EN: Check both axes, Escape rollback and release outside with the owner stopped.
 * RU: Проверить обе оси, отмену Escape и отпускание вне окна при остановленном владельце. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static int scrolled;
    static unsigned unscrolled_body;
    static unsigned vertical_body;
    static unsigned chrome;
    static Uint32 window_id;
    const unsigned thumb = 0x86a0a8;
    const unsigned current_chrome = pixel(renderer, 444, 18);
    const int vertical = vertical_thumb(renderer);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    switch (phase)
    {
    case 0:
        if (vertical == 34 && pixel(renderer, 308, 244) == thumb && source_visible(renderer, 300, 23))
        {
            ++phase;
            chrome = current_chrome;
            unscrolled_body = body(renderer);
            gate("table-ready");
            if (!SDL_AddTimer(20, start_scroll, NULL))
            {
                exit(2);
            }
        }
        break;
    case 1:
        if (vertical >= 60 && body(renderer) != unscrolled_body)
        {
            ++phase;
            scrolled = vertical;
            vertical_body = body(renderer);
            source_scroll(1);
        }
        break;
    case 2:
        if (vertical == scrolled && pixel(renderer, 308, 244) != thumb && body(renderer) != vertical_body)
        {
            ++phase;
            button(SDL_MOUSEBUTTONDOWN, 456, 228);
        }
        break;
    case 3:
        if (vertical > scrolled + 45)
        {
            ++phase;
            chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
            button(SDL_MOUSEBUTTONUP, 456, 228);
        }
        break;
    case 4:
        if (vertical == scrolled)
        {
            ++phase;
            button(SDL_MOUSEBUTTONDOWN, 456, vertical + 3);
            button(SDL_MOUSEBUTTONUP, 600, 450);
        }
        break;
    case 5:
        if (vertical > scrolled + 45 && current_chrome == chrome && pixel(renderer, 456, 237) == thumb)
        {
            ++phase;
            puts("PASS AS3 source consumed fractional wheel vertically and with Shift horizontally, "
                 "cancelled and released outside with Dis paused");
            fflush(stdout);
            gate("table-shifted");
            window_id = SDL_GetWindowID(SDL_RenderGetWindow(renderer));
            if (!SDL_AddTimer(20, finish_scroll, &window_id))
            {
                exit(2);
            }
        }
        break;
    }
    present(renderer);
}

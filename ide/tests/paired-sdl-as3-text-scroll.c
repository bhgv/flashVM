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
static void wheel(int x, int y, float horizontal, float vertical)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEWHEEL;
    event.wheel.preciseX = horizontal;
    event.wheel.preciseY = vertical;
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


/* EN: Every sample is smaller than one normalized line.
 * RU: Каждый отсчёт меньше одной строки после нормализации. */
static void source_scroll(float horizontal, float vertical, unsigned count)
{
    while (count--)
    {
        wheel(345, 95, horizontal, vertical);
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
    if (getenv("FVM_REPLAY_GROUPED_TEXT_SCROLL"))
    {
        gate("mdi-wheel-sent");
        for (unsigned sample = 0; sample < 32; ++sample)
        {
            wheel(440, 126, -0.125f, -0.125f);
        }
    }
    else
    {
        source_scroll(0, -0.125f, 32);
    }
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
static unsigned body(SDL_Renderer *renderer, int x, int y)
{
    const SDL_Rect region = {x, y, 44, 32};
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


/* EN: The source viewport ends above Run and Debug. Its gutter width
 * determines the left edge of the horizontal rail.
 * RU: Область текста кончается над Пуском и Отладкой. Левый край
 * горизонтальной полосы зависит от ширины поля номеров строк. */
enum
{
    TextLeft = 295,     /* First horizontal thumb pixel / Левый пиксель бегунка. */
    TextRailY = 232,    /* Rail center / Середина полосы. */
    TextPageY = 218,    /* Track below the thumb / Полоса ниже бегунка. */
    TextBottom = 225    /* Vertical endpoint / Нижняя точка. */
};


/* EN: Find the first thumb pixel on the retained vertical rail.
 * RU: Найти первый пиксель бегунка на сохранённой вертикальной полосе. */
static int vertical_thumb(SDL_Renderer *renderer)
{
    for (int y = 33; y <= TextBottom; ++y)
    {
        if (pixel(renderer, 456, y) == 0x86a0a8)
        {
            return y;
        }
    }
    return 0;
}


/* EN: Find the left edge of the horizontal thumb in the text viewport.
 * RU: Найти левую границу горизонтального бегунка. */
static int horizontal_thumb(SDL_Renderer *renderer)
{
    for (int x = TextLeft; x < 450; ++x)
    {
        if (pixel(renderer, x, TextRailY) == 0x86a0a8)
        {
            return x;
        }
    }
    return 0;
}


/* EN: Put the same source in an MDI group and exercise its marked body.
 * RU: Поместить тот же исходник в группу MDI и прокрутить отмеченное тело. */
static void grouped_scroll(SDL_Renderer *renderer)
{
    static int phase;
    static unsigned before;
    static Uint32 window_id;
    if (phase == 0 && vertical_thumb(renderer) == 34 && source_visible(renderer, 300, 23))
    {
        SDL_Event release = {0};
        ++phase;
        fputs("AS3 text scroll requested MDI grouping\n", stderr);
        chord(SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
        release.type = SDL_KEYUP;
        release.key.state = SDL_RELEASED;
        release.key.keysym.sym = SDLK_LCTRL;
        release.key.keysym.scancode = SDL_SCANCODE_LCTRL;
        post(&release);
    }
    else if (phase == 1 && pixel(renderer, 135, 39) == 0xb7d9e7)
    {
        ++phase;
        before = body(renderer, 394, 116);
        fputs("AS3 text scroll visible MDI group\n", stderr);
        gate("table-ready");
        if (!SDL_AddTimer(20, start_scroll, NULL))
        {
            exit(2);
        }
    }
    else if (phase == 2 && !access("mdi-wheel-sent", F_OK) && body(renderer, 394, 116) != before)
    {
        ++phase;
        puts("PASS AS3 grouped source scrolled with Dis paused");
        fflush(stdout);
        gate("table-shifted");
        window_id = SDL_GetWindowID(SDL_RenderGetWindow(renderer));
        if (!SDL_AddTimer(20, finish_scroll, &window_id))
        {
            exit(2);
        }
    }
}


/* EN: Check both axes, Escape rollback and release outside with the owner stopped.
 * RU: Проверить обе оси, отмену Escape и отпускание вне окна при остановленном владельце. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static int reported;
    static int scrolled;
    static int across;
    static unsigned unscrolled_body;
    static unsigned vertical_body;
    static unsigned chrome;
    static Uint32 window_id;
    const unsigned thumb = 0x86a0a8;
    const unsigned current_chrome = pixel(renderer, 444, 18);
    const int vertical = vertical_thumb(renderer);
    const int horizontal = horizontal_thumb(renderer);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    if (getenv("FVM_REPLAY_GROUPED_TEXT_SCROLL"))
    {
        grouped_scroll(renderer);
        present(renderer);
        return;
    }
    switch (phase)
    {
    case 0:
        if (vertical == 34 && horizontal == TextLeft && source_visible(renderer, 300, 23))
        {
            ++phase;
            chrome = current_chrome;
            unscrolled_body = body(renderer, 314, 35);
            gate("table-ready");
            if (!SDL_AddTimer(20, start_scroll, NULL))
            {
                exit(2);
            }
        }
        break;
    case 1:
        if (vertical >= 60 && body(renderer, 314, 35) != unscrolled_body)
        {
            ++phase;
            scrolled = vertical;
            vertical_body = body(renderer, 314, 35);
            source_scroll(-0.125f, 0, 12);
        }
        break;
    case 2:
        if (vertical == scrolled && horizontal > TextLeft && body(renderer, 314, 35) != vertical_body)
        {
            ++phase;
            across = horizontal;
            source_scroll(0.125f, 0.125f, 8);
        }
        break;
    case 3:
        if (vertical < scrolled && horizontal >= TextLeft && horizontal < across)
        {
            ++phase;
            across = horizontal;
            scrolled = vertical;
            shift(SDL_KEYDOWN);
            source_scroll(0, -0.125f, 6);
            shift(SDL_KEYUP);
        }
        break;
    case 4:
        if (vertical == scrolled && horizontal > across)
        {
            ++phase;
            button(SDL_MOUSEBUTTONDOWN, 456, TextPageY);
        }
        break;
    case 5:
        if (vertical > scrolled + 45)
        {
            ++phase;
            chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
            button(SDL_MOUSEBUTTONUP, 456, TextPageY);
        }
        break;
    case 6:
        if (vertical == scrolled)
        {
            ++phase;
            button(SDL_MOUSEBUTTONDOWN, 456, vertical + 3);
            button(SDL_MOUSEBUTTONUP, 600, 450);
        }
        break;
    case 7:
        if (vertical > scrolled + 45 && current_chrome == chrome && pixel(renderer, 456, TextBottom) == thumb)
        {
            ++phase;
            puts("PASS AS3 source consumed fractional wheel on both axes, diagonally and with Shift, "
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
    if (phase != reported)
    {
        reported = phase;
        fprintf(stderr, "AS3 text scroll phase %d at %d,%d\n", phase, horizontal, vertical);
    }
    present(renderer);
}

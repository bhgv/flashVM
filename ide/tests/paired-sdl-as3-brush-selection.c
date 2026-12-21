/* Copyright (c) 2026 bhgv
 * EN: Recolor a retained ActionScript brush draft through the real palette.
 * RU: Перекрасить сохранённое выделение мазка ActionScript штатной палитрой.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>

enum { StartX = 184, EndX = 336, BrushY = 224 };
static SDL_atomic_t selector_opened; /* EN/RU: Visible menu reached / меню показано. */


/* EN: Draw one ordinary horizontal stroke before entering Selection mode.
 * RU: Провести обычный горизонтальный мазок до перехода в Selection. */
static void draw_brush(void)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = StartX;
    event.button.y = BrushY;
    post(&event);
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = EndX;
    event.motion.y = BrushY;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = EndX;
    event.button.y = BrushY;
    post(&event);
}


/* EN: Match an antialiased horizontal stroke by its color within the three center rows.
 * RU: Найти цвет сглаженного горизонтального мазка в трёх центральных строках. */
static int painted(SDL_Renderer *renderer, unsigned color)
{
    for (int dy = -1; dy <= 1; dy++)
    {
        const unsigned sample = pixel(renderer, 240, BrushY + dy);
        const int red = (int)(sample >> 16) - (int)(color >> 16);
        const int green = (int)(sample >> 8 & 255) - (int)(color >> 8 & 255);
        const int blue = (int)(sample & 255) - (int)(color & 255);
        if (abs(red) <= 8 && abs(green) <= 8 && abs(blue) <= 8)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Recognize the pale blue selection bounds above or below the selected contour.
 * RU: Узнать светло-синюю рамку выше или ниже выделенного контура. */
static int marked(SDL_Renderer *renderer)
{
    for (int dy = -4; dy <= 4; dy++)
    {
        const unsigned color = pixel(renderer, 232, BrushY + dy);
        const unsigned red = color >> 16;
        const unsigned green = color >> 8 & 255;
        const unsigned blue = color & 255;
        if (green > red + 9 && blue > green + 6 && red > 175)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Track the brush mode label through the acknowledged toolbar change.
 * RU: Отследить подпись режима после подтверждения команды панели. */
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


/* EN: Retry the toolbar click until its menu is visible. A late view receipt
 * can defer input on an emulated host.
 * RU: Повторять щелчок до показа списка. Подтверждение снимка на эмуляторе
 * может задержать приём команды. */
static Uint32 SDLCALL open_modes(Uint32 delay, void *data)
{
    (void)data;
    if (SDL_AtomicGet(&selector_opened))
    {
        return 0;
    }
    click(327, 59);
    return delay;
}


/* EN: Wait for Dis to stop before clicking the palette's green fill swatch.
 * RU: Щёлкнуть зелёный образец заливки после остановки Dis. */
static Uint32 SDLCALL recolor(Uint32 delay, void *data)
{
    (void)data;
    if (access("dis-paused", F_OK))
    {
        return delay;
    }
    click(448, 157);
    return 0;
}


/* EN: Save the recolored path and close through the native window control.
 * RU: Сохранить перекрашенный путь и закрыть штатное окно. */
static Uint32 SDLCALL save_and_close(Uint32 delay, void *data)
{
    char bytes[8192];
    FILE *source = NULL;
    if (access("dis-resumed", F_OK))
    {
        return delay;
    }
    source = fopen("Scene.svg", "r");
    if (source)
    {
        size_t used = fread(bytes, 1, sizeof(bytes) - 1, source);
        fclose(source);
        bytes[used] = '\0';
        if (strstr(bytes, "fill=\"#229955\" stroke=\"none\""))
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


/* EN: Create, select, recolor, revert and save a local path in the installed IDE.
 * RU: Создать, выделить, перекрасить, отменить и сохранить мазок в установленной IDE. */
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
    }
    if (phase == 0 && pixel(renderer, 240, 138) == 0xe18437 && pixel(renderer, 102, 120) == 0xaed4f2)
    {
        ++phase;
        draw_brush();
    }
    else if (phase == 1 && painted(renderer, 0x245ac4))
    {
        ++phase;
        click(112, 54);
    }
    else if (phase == 2 && pixel(renderer, 102, 48) == 0xaed4f2)
    {
        ++phase;
        click(232, BrushY);
    }
    else if (phase == 3 && marked(renderer))
    {
        ++phase;
        click(112, 120);
    }
    else if (phase == 4 && pixel(renderer, 102, 120) == 0xaed4f2 && pixel(renderer, 330, 54) == 0xe2ebf6)
    {
        ++phase;
        normal = mode_label(renderer);
        if (!SDL_AddTimer(1800, open_modes, NULL))
        {
            exit(2);
        }
    }
    else if (phase == 5 && pixel(renderer, 330, 99) == 0xf2f5fa)
    {
        ++phase;
        SDL_AtomicSet(&selector_opened, 1);
        click(327, 137);
    }
    else if (phase == 6 && pixel(renderer, 330, 99) != 0xf2f5fa &&
             mode_label(renderer) != normal && painted(renderer, 0x245ac4))
    {
        ++phase;
        FILE *marker = fopen("table-ready", "w");
        if (!marker || fclose(marker) || !SDL_AddTimer(10, recolor, NULL))
        {
            exit(2);
        }
    }
    else if (phase == 7 && painted(renderer, 0x229955))
    {
        ++phase;
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    }
    else if (phase == 8 && painted(renderer, 0x245ac4))
    {
        ++phase;
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
    }
    else if (phase == 9 && painted(renderer, 0x229955) && pixel(renderer, 240, 138) == 0xe18437)
    {
        ++phase;
        puts("PASS AS3 recolored the retained draft through Selection, with local Undo and Redo");
        fflush(stdout);
        FILE *marker = fopen("table-shifted", "w");
        if (!marker || fclose(marker))
        {
            exit(2);
        }
        window_id = SDL_GetWindowID(SDL_RenderGetWindow(renderer));
        if (!SDL_AddTimer(250, save_and_close, &window_id))
        {
            exit(2);
        }
    }
    present(renderer);
}

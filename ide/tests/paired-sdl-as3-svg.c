/* Copyright (c) 2026 bhgv
 * EN: Drive SVG Open and Close through the paired AS3 desktop and check the rendered path colors.
 * RU: Проверить Open и Close для SVG через рабочий стол AS3 и сверить цвета контуров.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>

static int step; /* Number of admitted replay transitions. */


/* EN: Require an area of the expected fill in the canvas, excluding window chrome.
 * RU: Проверить площадь ожидаемой заливки на холсте вне рамок окон. */
static int has_fill(SDL_Renderer *renderer, unsigned int color)
{
    enum { Width = 840, Height = 470 };
    const SDL_Rect region = {81, 65, Width, Height};
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread canvas readback. */
    unsigned int matches = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        unsigned int rgb = ((unsigned int)pixels[byte] << 16) |
            ((unsigned int)pixels[byte + 1] << 8) | pixels[byte + 2];
        if (rgb == color && ++matches >= 60)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Locate the empty upper strip of the SVG paper before replaying a stroke.
 * RU: Найти пустую верхнюю полосу бумаги SVG перед воспроизведением штриха. */
static int paper(SDL_Renderer *renderer, int *px, int *py)
{
    enum { Width = 820, Height = 470 };
    const SDL_Rect region = {81, 65, Width, Height};
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread canvas readback. */
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (int y = 0; y + 10 < Height; y += 2)
    {
        for (int x = 0; x + 120 < Width; x += 2)
        {
            const unsigned char *first = pixels + (y * Width + x) * 3;
            const unsigned char *last = pixels + ((y + 10) * Width + x + 120) * 3;
            if (first[0] == 255 && first[1] == 255 && first[2] == 255 &&
                last[0] == 255 && last[1] == 255 && last[2] == 255)
            {
                *px = region.x + x + 12;
                *py = region.y + y + 10;
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Draw an open stroke with genuine SDL press, motion and release events.
 * RU: Нарисовать открытый штрих настоящими событиями нажатия, движения и отпускания SDL. */
static void stroke(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
    for (int at = 5; at <= 100; at += 5)
    {
        event.type = SDL_MOUSEMOTION;
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x + at;
        event.motion.y = y;
        post(&event);
    }
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = x + 100;
    event.button.y = y;
    post(&event);
}


/* EN: Open, retire and reopen independent vector pane owners using public input.
 * RU: Открыть, закрыть и заново открыть независимые векторные окна штатным вводом. */
static void advance(SDL_Renderer *renderer)
{
    int x, y;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 13, 61) != 0x30445b) { return; }
        click(25, 61);
        break;
    case 1:
        if (pixel(renderer, 85, 61) != 0x30445b) { return; }
        click(110, 63);
        break;
    case 2:
        if (pixel(renderer, 660, 283) != 0x293d53) { return; }
        submit_path("/Контур.svg", 0);
        break;
    case 3:
        if (!has_fill(renderer, 0xe18437) || !has_fill(renderer, 0x741ee9) || !paper(renderer, &x, &y)) { return; }
        puts("PASS AS3 rendered straight and curved SVG paths");
        stroke(x, y);
        break;
    case 4:
        if (!has_fill(renderer, 0x245ac4)) { return; }
        puts("PASS AS3 committed a native SVG brush stroke");
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 5:
        if (has_fill(renderer, 0x245ac4) || !has_fill(renderer, 0xe18437)) { return; }
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        break;
    case 6:
        if (!has_fill(renderer, 0x245ac4)) { return; }
        puts("PASS AS3 undid and restored the SVG brush stroke");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL | KMOD_SHIFT);
        break;
    case 7:
        if (pixel(renderer, 660, 283) != 0x293d53) { return; }
        submit_path("/Копия.svg", 1);
        break;
    case 8:
        if (pixel(renderer, 660, 283) == 0x293d53 || access("Копия.svg", F_OK) != 0) { return; }
        chord(SDLK_w, SDL_SCANCODE_W, KMOD_CTRL);
        break;
    case 9:
        if (has_fill(renderer, 0xe18437) || has_fill(renderer, 0x245ac4)) { return; }
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        break;
    case 10:
        if (pixel(renderer, 660, 283) != 0x293d53) { return; }
        submit_path("/Копия.svg", 0);
        break;
    case 11:
        if (!has_fill(renderer, 0xe18437) || !has_fill(renderer, 0x245ac4)) { return; }
        puts("PASS AS3 reopened the saved SVG with the stroke");
        chord(SDLK_w, SDL_SCANCODE_W, KMOD_CTRL);
        break;
    case 12:
        if (has_fill(renderer, 0xe18437) || has_fill(renderer, 0x245ac4)) { return; }
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        break;
    case 13:
        if (pixel(renderer, 660, 283) != 0x293d53) { return; }
        submit_path("/other.svg", 0);
        break;
    case 14:
        if (!has_fill(renderer, 0x19bd85) || has_fill(renderer, 0xe18437)) { return; }
        puts("PASS AS3 replaced the closed SVG window geometry");
        click(25, 61);
        break;
    case 15:
        if (pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(110, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN: Run the replay on the owning SDL renderer before its normal presentation.
 * RU: Выполнить сценарий у владельца растеризатора SDL перед обычным показом. */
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
    advance(renderer);
    present_real(renderer);
}

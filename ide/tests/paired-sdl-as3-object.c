/* Copyright (c) 2026 bhgv
 * EN: Edit all three bound sources through the actual canvas menu and shelf.
 * RU: Редактировать три привязанных исходника через меню холста и полку.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>

static int step;
static int px;
static int py;
static int profile;
static int shelf;

/* EN/RU: Click using the physical secondary button / щёлкнуть правой кнопкой мыши. */
static void secondary(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_RIGHT;
    event.button.state = SDL_PRESSED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.state = SDL_RELEASED;
    post(&event);
}

/* EN/RU: Locate the painted clip away from the border / найти окрашенную область клипа. */
static int clip_pixel(SDL_Renderer *renderer)
{
    const SDL_Rect region = {160, 44, 510, 411};
    static unsigned char pixels[510 * 411 * 3];
    int x, y;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 510 * 3) != 0)
    {
        return 0;
    }
    for (y = 0; y < region.h - 42; y += 3)
    {
        for (x = 0; x < region.w - 24; x += 3)
        {
            const unsigned char *sample = pixels + (y * region.w + x) * 3;
            const unsigned char *inside = sample + (24 * region.w + 12) * 3;
            if (sample[0] == 0xe0 && sample[1] == 0x44 && sample[2] == 0x44 &&
                inside[0] == 0xe0 && inside[1] == 0x44 && inside[2] == 0x44)
            {
                px = region.x + x + 12;
                py = region.y + y + 24;
                return 1;
            }
        }
    }
    return 0;
}

static void advance(SDL_Renderer *renderer)
{
    const char *scripts[] = {"trace(101);", "trace(\"AS2 Привет\");", "trace(\"AS3 Привет\");"};
    int x, y;
    switch (step)
    {
    case 0:
        if (!clip_pixel(renderer)) { return; }
        if (profile == 1)
        {
            click(px, py);
            click(962, 126);
        }
        else
        {
            secondary(px, py);
        }
        break;
    case 1:
        if (profile == 1)
        {
            if (pixel(renderer, 668, 113) != 0x293d53) { return; }
            if (!shelf)
            {
                click(795, 190);
                shelf = 1;
                return;
            }
            if (pixel(renderer, 668, 230) != 0x293d53) { return; }
            click(795, 193);
        }
        else
        {
            if (pixel(renderer, px + 6, py + 4) != 0x30445b) { return; }
            int row = profile == 4 ? 6 : profile;
            click(px + 22, py + 16 + 31 * row);
            if (profile == 3)
            {
                step = 3; /* Wait for the conversion receipt without opening a draft. */
            }
        }
        break;
    case 2:
        if (!title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        click(x + 54, y + 31);
        select_all();
        type_text(scripts[profile > 2 ? 2 : profile]);
        break;
    case 3:
        if (pixel(renderer, 947, 50) != 0x30445b) { return; }
        click(962, 59);
        break;
    case 4:
        if (pixel(renderer, 431, 8) != 0x28554a) { return; }
        if (profile == 3)
        {
            click(962, 60);
            step = 5;
        }
        else
        {
            click(962, 94);
        }
        break;
    case 5:
        if (pixel(renderer, 947, 247) != 0x202e40) { return; }
        click(962, 60);
        break;
    case 6:
        if (pixel(renderer, 668, 50) != 0x293d53) { return; }
        click(790, 95);
        break;
    case 7:
        if (pixel(renderer, 280, 160) != 0x293d53) { return; }
        submit_path("/Saved.svg", 1);
        break;
    case 8:
        if (pixel(renderer, 660, 283) == 0x293d53 || access("Saved.svg", F_OK) != 0) { return; }
        puts("PASS AS3 saved the object edit from native menus");
        click(25, 61);
        break;
    case 9:
        if (pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(109, 187);
        break;
    default:
        return;
    }
    fprintf(stdout, "object replay profile %d step %d\n", profile, step);
    fflush(stdout);
    step++;
}

/* EN/RU: Inject events between presented frames / ввести события между кадрами. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *);
    if (present_real == NULL)
    {
        const char *selected = getenv("FVM_OBJECT_PROFILE");
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        profile = selected == NULL ? 0 : atoi(selected);
        if (profile < 0 || profile > 4) { exit(2); }
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (present_real == NULL)
        {
            exit(2);
        }
    }
    advance(renderer);
    present_real(renderer);
}

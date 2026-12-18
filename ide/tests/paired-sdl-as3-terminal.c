/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 Limbo run console through input, output and end of file.
 * RU: Проверить AS3-консоль запуска Limbo через ввод, вывод и конец файла.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

static int step; /* Number of admitted replay transitions. */


/* EN: Find a painted command entry and count occupied transcript rows.
 * RU: Найти отрисованное поле команды и сосчитать строки журнала с текстом. */
static int transcript(SDL_Renderer *renderer, int *entry_x, int *entry_y)
{
    enum { Width = 850, Height = 535 };
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread raster sample. */
    const SDL_Rect region = {80, 55, Width, Height};
    int rows = 0;
    int previous = -8;
    *entry_x = 0;
    *entry_y = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (int y = 0; y < Height; ++y)
    {
        int glyphs = 0;
        for (int x = 0; x < Width; ++x)
        {
            const unsigned char *sample = pixels + (y * Width + x) * 3;
            const unsigned int color = ((unsigned int)sample[0] << 16) |
                ((unsigned int)sample[1] << 8) | sample[2];
            if (color == 0x213345 && *entry_x == 0)
            {
                *entry_x = region.x + x + 12;
                *entry_y = region.y + y + 5;
            }
            if (region.y + y >= 330 && sample[0] >= 128 && sample[1] > sample[0] &&
                sample[2] > sample[0] && sample[1] >= sample[2] - 3)
            {
                ++glyphs;
            }
        }
        if (glyphs >= 3)
        {
            if (y - previous >= 4)
            {
                ++rows;
            }
            previous = y;
        }
    }
    return rows;
}


/* EN: Submit one SDL keyboard key with the requested modifiers.
 * RU: Передать клавишу SDL с указанными модификаторами. */
static void key(SDL_Keycode code, SDL_Scancode scan, Uint16 modifiers)
{
    SDL_Event event = {0};
    event.type = SDL_KEYDOWN;
    event.key.state = SDL_PRESSED;
    event.key.keysym.sym = code;
    event.key.keysym.scancode = scan;
    event.key.keysym.mod = modifiers;
    post(&event);
    event.type = SDL_KEYUP;
    event.key.state = SDL_RELEASED;
    post(&event);
}


/* EN: Wait for the rendered peer before sending the next input step.
 * RU: Дождаться отрисованного состояния перед очередным событием ввода. */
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
        submit_path("/console.b", 0);
        break;
    case 3:
        if (!title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        click(25, 94);
        break;
    case 4:
        if (pixel(renderer, 85, 219) != 0x30445b) { return; }
        click(110, 218);
        break;
    case 5:
        if (transcript(renderer, &x, &y) < 2 || x == 0) { return; }
        puts("PASS AS3 Limbo Run painted stdout and stderr");
        click(x, y);
        type_text("probe line");
        key(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        break;
    case 6:
        if (transcript(renderer, &x, &y) < 4 || x == 0) { return; }
        puts("PASS AS3 Limbo Run printed a reply to the submitted line");
        click(x, y);
        key(SDLK_d, SDL_SCANCODE_D, KMOD_CTRL);
        break;
    case 7:
        if (transcript(renderer, &x, &y) < 5 || x != 0) { return; }
        puts("PASS AS3 Limbo Run delivered EOF and retired its input");
        click(25, 61);
        break;
    case 8:
        if (pixel(renderer, 85, 159) != 0x30445b) { return; }
        click(110, 156);
        break;
    case 9:
        if (transcript(renderer, &x, &y) != 0 || !title(renderer, 0x4b657d, &x, &y) ||
            !source_visible(renderer, x, y)) { return; }
        click(25, 94);
        break;
    case 10:
        if (pixel(renderer, 85, 250) != 0x30445b) { return; }
        click(110, 249);
        break;
    case 11:
        transcript(renderer, &x, &y);
        if (x == 0) { return; }
        puts("PASS AS3 Term opened the interactive Inferno shell");
        click(25, 61);
        break;
    case 12:
        if (pixel(renderer, 85, 159) != 0x30445b) { return; }
        click(110, 156);
        break;
    case 13:
        transcript(renderer, &x, &y);
        if (x != 0 || !title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        puts("PASS AS3 closed the active shell and returned to the source");
        click(25, 61);
        break;
    case 14:
        if (pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(110, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN: Observe UI state before calling the real SDL presentation.
 * RU: Проверить состояние интерфейса перед штатным показом SDL. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *);
    if (!present_real)
    {
        present_real = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        if (!present_real)
        {
            exit(2);
        }
    }
    advance(renderer);
    present_real(renderer);
}

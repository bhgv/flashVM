/* Copyright (c) 2026 bhgv
 * EN: Run a native AS3 build and inspect the isolated Test Movie frame and trace.
 * RU: Запустить нативную сборку AS3 и проверить кадр и trace отдельного Test Movie.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

static int step; /* Number of admitted replay transitions. */


/* EN: Distinguish the guest's filled rectangle and text trace in the Test Movie view.
 * RU: Найти залитый прямоугольник гостя и текст trace в окне Test Movie. */
static int guest_frame(SDL_Renderer *renderer, unsigned int color)
{
    enum { Width = 620, Height = 441 };
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread raster sample. */
    const SDL_Rect region = {190, 103, Width, Height};
    int shape = 0, trace = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (int y = 0; y < Height; ++y)
    {
        for (int x = 0; x < Width; ++x)
        {
            const unsigned char *sample = pixels + (y * Width + x) * 3;
            const unsigned int actual = ((unsigned int)sample[0] << 16) |
                ((unsigned int)sample[1] << 8) | sample[2];
            if (y < 338 && actual == color)
            {
                ++shape;
            }
            if (y >= 346 && sample[0] >= 128 && sample[1] > sample[0] &&
                sample[2] > sample[0] && sample[1] >= sample[2] - 3)
            {
                ++trace;
            }
        }
    }
    return shape > 100 && trace > 12;
}


/* EN: Step through source Open, Run, guest close and desktop quit.
 * RU: Выполнить открытие исходника, запуск, закрытие гостя и выход из IDE. */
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
        submit_path("/Preview.as3", 0);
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
        if (!guest_frame(renderer, 0x24b892)) { return; }
        puts("PASS AS3 Run presented the compiled SWF and guest trace");
        click(227, 140);
        break;
    case 6:
        if (!guest_frame(renderer, 0xc85825)) { return; }
        puts("PASS AS3 forwarded the pointer to the SWF guest");
        click(774, 81);
        break;
    case 7:
        if (guest_frame(renderer, 0xc85825) || !title(renderer, 0x4b657d, &x, &y) ||
            !source_visible(renderer, x, y)) { return; }
        puts("PASS AS3 closed Test Movie and returned to the source");
        click(25, 61);
        break;
    case 8:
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

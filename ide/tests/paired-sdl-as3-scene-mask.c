/* Copyright (c) 2026 bhgv
 * EN: Drive an authored timeline mask through the native SDL input path.
 * RU: Проверить авторскую маску таймлайна через штатный ввод SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


enum { MaskColor = 0xe04444, ArtColor = 0x229955, Playhead = 0x478991, Selected = 0xbfd9e8 };


/* EN: Locate one flat color in a borrowed renderer region, including its whole extent.
 * RU: Найти сплошной цвет и его границы в области заимствованного рендера. */
static SDL_Rect area(SDL_Renderer *renderer, SDL_Rect region, unsigned int color)
{
    enum { Width = 440, Height = 290 };
    static unsigned char pixels[Width * Height * 3];
    int left = region.w;
    int top = region.h;
    int right = 0;
    int bottom = 0;
    if (region.w > Width || region.h > Height ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, region.w * 3) != 0)
    {
        return (SDL_Rect){0};
    }
    for (int y = 0; y < region.h; ++y)
    {
        for (int x = 0; x < region.w; ++x)
        {
            const unsigned char *sample = pixels + (y * region.w + x) * 3;
            const unsigned int rgb = ((unsigned int)sample[0] << 16) | ((unsigned int)sample[1] << 8) | sample[2];
            if (rgb == color)
            {
                left = SDL_min(left, x);
                top = SDL_min(top, y);
                right = SDL_max(right, x + 1);
                bottom = SDL_max(bottom, y + 1);
            }
        }
    }
    return (SDL_Rect){region.x + left, region.y + top, SDL_max(0, right - left), SDL_max(0, bottom - top)};
}


/* EN: Compare the reopened clipped shape against the original pre-mask art width.
 * RU: Сравнить повторно открытый рисунок под маской с исходной шириной рисунка. */
static void reopen(SDL_Renderer *renderer, SDL_Rect art, SDL_Rect mask)
{
    static int complete;
    if (!complete && mask.w == 0 && art.w > 15)
    {
        FILE *bounds = fopen("mask-width", "r");
        int original = 0;
        if (bounds == NULL || fscanf(bounds, "%d", &original) != 1 || fclose(bounds) != 0 || art.w >= original / 2)
        {
            exit(2);
        }
        complete = 1;
        puts("PASS AS3 reopened the clipped exposure from SVG");
        close_native_window(renderer);
    }
}


/* EN: Observe distinct pixels on both sides of the stencil before editing and after each action.
 * RU: Сверить пиксели по обе стороны маски до правки и после каждого действия. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;
    static SDL_Point matrix;
    static SDL_Rect original;
    const SDL_Rect canvas = {166, 94, 250, 155};
    const SDL_Rect palette = {490, 133, 405, 159};
    const SDL_Rect art = area(renderer, canvas, ArtColor);
    const SDL_Rect mask = area(renderer, canvas, MaskColor);
    if (getenv("FVM_REOPEN_SCENE_MASK") != NULL)
    {
        reopen(renderer, art, mask);
        return;
    }
    const int first = mask.w == 0 && art.w > 15 && art.w < original.w / 2 && abs(art.x - original.x) <= 2;
    const int second = mask.w == 0 && art.w > 15 && art.w < original.w / 2 && art.x > original.x + original.w / 2;
    const int prompt = pixel(renderer, 660, 283) == 0x293d53;
    if (phase == 0 && mask.w > 40 && art.w > 40 && pixel(renderer, 555, 51) == 0xffcb71)
    {
        original = art;
        click(630, 43);
    }
    else if (phase == 1)
    {
        const SDL_Rect playhead = area(renderer, palette, Playhead);
        if (playhead.w != 19 || playhead.h < 32 || pixel(renderer, 650, 51) != 0xffcb71)
        {
            return;
        }
        matrix = (SDL_Point){playhead.x, playhead.y};
        if (pixel(renderer, matrix.x - 4, matrix.y + 8) == Selected)
        {
            ++phase;
            click(matrix.x + 255, matrix.y + 24);
        }
        else
        {
            click(matrix.x - 70, matrix.y + 8);
        }
    }
    else if (phase == 2 && pixel(renderer, matrix.x - 4, matrix.y + 8) == Selected)
    {
        click(matrix.x + 255, matrix.y + 24);
    }
    else if (phase == 3 && first)
    {
        puts("PASS AS3 applied a timeline mask and removed the mask artwork from paint");
        click(matrix.x + 26, matrix.y + 24);
    }
    else if (phase == 4 && second)
    {
        puts("PASS AS3 clipped the second exposure with its own mask key");
        click(matrix.x + 255, matrix.y + 24);
    }
    else if (phase == 5 && mask.w > 40 && art.w == original.w)
    {
        puts("PASS AS3 cleared the mask without changing the target artwork");
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    }
    else if (phase == 6 && (first || second))
    {
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
    }
    else if (phase == 7 && mask.w > 40 && art.w == original.w)
    {
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    }
    else if (phase == 8 && (first || second))
    {
        puts("PASS AS3 restored the timeline mask with Undo and Redo");
        click(967, 20);
    }
    else if (phase == 9 && pixel(renderer, 765, 257) == 0x252b2e)
    {
        click(847, 84);
    }
    else if (phase == 10 && prompt)
    {
        submit_path("/Masked.svg", 1);
    }
    else if (phase == 11 && !prompt && access("Masked.svg", F_OK) == 0)
    {
        FILE *bounds = fopen("mask-width", "w");
        if (bounds == NULL || fprintf(bounds, "%d\n", original.w) < 0 || fclose(bounds) != 0)
        {
            exit(2);
        }
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 scene mask phase %d\n", phase);
    ++phase;
}


/* EN: Inspect borrowed pixels on the SDL owner immediately before presentation.
 * RU: Проверить заимствованные пиксели в потоке SDL непосредственно перед показом. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    if (present == NULL)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (present == NULL)
        {
            exit(2);
        }
    }
    advance(renderer);
    present(renderer);
}

/* Copyright (c) 2026 bhgv
 * EN: Select a scene exposure and open nested MovieClips with native SDL clicks.
 * RU: Выбирать кадр сцены и открывать вложенные MovieClip штатными событиями SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>


/* EN: Locate a solid color run in the stated stage rectangle.
 * RU: Найти сплошной отрезок нужного цвета в прямоугольнике сцены. */
static int find_color(SDL_Renderer *renderer, SDL_Rect region, unsigned int color, int run, SDL_Point *point)
{
    enum { Width = 900, Height = 440 };
    static unsigned char pixels[Width * Height * 3]; /* SDL-owner buffer / буфер потока SDL. */
    if (region.w > Width || region.h > Height ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, region.w * 3) != 0)
    {
        return 0;
    }
    for (int y = 0; y < region.h; ++y)
    {
        int length = 0;
        for (int x = 0; x < region.w; ++x)
        {
            const unsigned char *sample = pixels + (y * region.w + x) * 3;
            const unsigned int rgb = ((unsigned int)sample[0] << 16) | ((unsigned int)sample[1] << 8) | sample[2];
            const int guide = color == 0x10a9bf && sample[2] >= 155 && sample[2] - sample[0] >= 60 &&
                sample[2] - sample[1] >= 7 && sample[2] - sample[1] <= 45;
            length = rgb == color || guide ? length + 1 : 0;
            if (length == run)
            {
                *point = (SDL_Point){region.x + x - run + 1, region.y + y};
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Post two closely spaced native clicks. The player supplies the doubleClick event.
 * RU: Отправить два близких штатных щелчка. Событие doubleClick формирует плеер. */
static void double_click(SDL_Point point)
{
    click(point.x, point.y);
    click(point.x, point.y);
}


/* EN: Ask SDL to present the unchanged window after the single-click window expires.
 * RU: Попросить SDL показать неизменившееся окно после интервала одиночного щелчка. */
static Uint32 SDLCALL expose(Uint32 delay, void *data)
{
    SDL_Event event = {0};
    (void)delay;
    event.type = SDL_WINDOWEVENT;
    event.window.event = SDL_WINDOWEVENT_EXPOSED;
    event.window.windowID = (Uint32)(uintptr_t)data;
    post(&event);
    return 0;
}


/* EN: Set guide coordinates, drag the ruler origin onto their intersection, and check its transient cross.
 * RU: Задать координаты направляющих, притянуть ноль к пересечению и проверить временный крестик. */
static int guide_turn(SDL_Renderer *renderer)
{
    static int phase;        /* Confirmed guide operation / подтверждённая операция с направляющими. */
    static SDL_Point column; /* Committed vertical guide pixel / пиксель вертикальной направляющей. */
    static SDL_Point row;    /* Committed horizontal guide pixel / пиксель горизонтальной направляющей. */
    const unsigned int cyan = 0x10a9bf;
    const unsigned int cross = 0xd03567;
    SDL_Event event = {0};
    if (phase == 0 && pixel(renderer, 161, 90) == 0xdbe3e4 && pixel(renderer, 264, 127) == 0xe04444)
    {
        click(387, 41);
    }
    else if (phase == 1 && pixel(renderer, 225, 57) == 0xffffff)
    {
        click(203, 59);
        type_text("320");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        click(295, 59);
        type_text("220");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
    }
    else if (phase == 2 && find_color(renderer, (SDL_Rect){171, 90, 245, 1}, cyan, 1, &column) &&
        find_color(renderer, (SDL_Rect){172, 115, 200, 80}, cyan, 12, &row))
    {
        click(835, 126);
    }
    else if (phase == 3 && pixel(renderer, 566, 135) == 0x242b2f)
    {
        click(535, 126);
    }
    else if (phase == 4 && pixel(renderer, 566, 135) == 0xffcb71)
    {
        event.type = SDL_MOUSEBUTTONDOWN;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = 159;
        event.button.y = 76;
        event.button.state = SDL_PRESSED;
        post(&event);
        event.type = SDL_MOUSEMOTION;
        event.motion.x = column.x + 3;
        event.motion.y = row.y + 3;
        event.motion.state = SDL_BUTTON_LMASK;
        post(&event);
    }
    else if (phase == 5 && pixel(renderer, column.x + 4, row.y - 1) == cross &&
        pixel(renderer, column.x, row.y - 4) == cross)
    {
        event.type = SDL_MOUSEBUTTONUP;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = column.x + 3;
        event.button.y = row.y + 3;
        event.button.state = SDL_RELEASED;
        post(&event);
    }
    else if (phase == 6 && pixel(renderer, column.x + 4, row.y - 1) != cross &&
        pixel(renderer, column.x, row.y - 4) != cross)
    {
        puts("PASS entered numeric guides and snapped the ruler zero on release");
        click(521, 43);
    }
    else
    {
        return phase == 7;
    }
    fprintf(stderr, "AS3 ruler phase %d\n", phase);
    ++phase;
    return 0;
}


/* EN: Check that the selected placement stays at its scene coordinates while its context dims.
 * RU: Проверить, что редактируемый клип остаётся на месте, а его окружение блекнет. */
static int muted(SDL_Renderer *renderer, SDL_Point point)
{
    const unsigned int rgb = pixel(renderer, point.x, point.y);
    const int red = (rgb >> 16) & 255;
    const int green = (rgb >> 8) & 255;
    const int blue = rgb & 255;
    return abs(red - green) < 40 && abs(red - blue) < 40 && abs(blue - green) < 40 &&
        red >= 80 && red < 247;
}


/* EN: Wait for the applied scene, Holder and Pulse at the same canvas bounds.
 * RU: Дождаться принятой сцены, Holder и Pulse в тех же границах холста. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;                /* Last verified transition / последний проверенный переход. */
    static SDL_Point matrix;         /* Root matrix origin / начало сетки корня. */
    static SDL_Point artwork;        /* Current MovieClip body's point / точка рисунка MovieClip. */
    static SDL_Point scene_title;    /* Root active title point / точка активного заголовка корня. */
    static SDL_Point outside;        /* Outside root artwork / рисунок вне клипа в корне. */
    static SDL_Point sibling;        /* Holder artwork outside Pulse / рисунок Holder вне Pulse. */
    static Uint32 single_click;      /* Time of the isolated click / время одиночного щелчка. */
    const SDL_Rect root = {165, 100, 295, 154};    /* Root drawing area / область рисунка корня. */
    const SDL_Rect palette = {490, 133, 405, 160}; /* Root scene matrix / сетка корневой сцены. */
    const SDL_Rect table = {83, 0, 850, 410};      /* Outlines of active editors / рамки активных редакторов. */
    SDL_Point active;
    if (!guide_turn(renderer))
    {
        return;
    }
    if (phase == 0 && find_color(renderer, table, 0x2546d4, 60, &scene_title) &&
        find_color(renderer, palette, 0x478991, 10, &matrix) &&
        find_color(renderer, root, 0xe04444, 12, &artwork) &&
        find_color(renderer, root, 0x245ac4, 10, &outside))
    {
        outside.x += 8;
        outside.y += 6;
        click(matrix.x + 25, matrix.y + 22);
    }
    else if (phase == 1 && pixel(renderer, matrix.x + 24, matrix.y + 21) == 0x478991 &&
        pixel(renderer, matrix.x + 4, matrix.y + 21) != 0x478991 &&
        find_color(renderer, root, 0x229955, 12, &artwork))
    {
        puts("PASS selected a layer and frame from the scene matrix");
        click(matrix.x + 5, matrix.y + 22);
    }
    else if (phase == 2 && find_color(renderer, root, 0xe04444, 12, &artwork))
    {
        click(112, 54);
    }
    else if (phase == 3 && pixel(renderer, 104, 49) == 0xaed4f2 &&
        find_color(renderer, root, 0xe04444, 12, &artwork))
    {
        artwork.x += 8;
        artwork.y += 6;
        click(artwork.x, artwork.y);
        single_click = SDL_GetTicks();
        Uint32 window = SDL_GetWindowID(SDL_RenderGetWindow(renderer));
        if (!SDL_AddTimer(650, expose, (void *)(uintptr_t)window))
        {
            exit(2);
        }
    }
    else if (phase == 4 && SDL_GetTicks() - single_click > 600 &&
        find_color(renderer, table, 0x2546d4, 60, &active) && active.x == scene_title.x && active.y == scene_title.y)
    {
        double_click(artwork);
    }
    else if (phase == 5 && muted(renderer, outside) &&
        find_color(renderer, table, 0x2546d4, 60, &active) && active.x == scene_title.x && active.y == scene_title.y &&
        pixel(renderer, artwork.x, artwork.y) == 0xe04444 &&
        find_color(renderer, root, 0xc28835, 10, &sibling))
    {
        sibling.x += 6;
        sibling.y += 1;
        double_click(artwork);
    }
    else if (phase == 6 && muted(renderer, outside) && muted(renderer, sibling) &&
        find_color(renderer, table, 0x2546d4, 60, &active) && active.x == scene_title.x && active.y == scene_title.y &&
        pixel(renderer, artwork.x, artwork.y) == 0xe04444)
    {
        puts("PASS native double-click entered Holder then Pulse in place with muted context");
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 scene navigation phase %d\n", phase);
    ++phase;
}


/* EN: Observe the borrowed SDL renderer immediately before presenting its pixels.
 * RU: Считать пиксели заимствованного рендера SDL перед показом. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *); /* Next SDL renderer / следующий обработчик SDL. */
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    advance(renderer);
    present(renderer);
}

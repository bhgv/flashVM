/* Copyright (c) 2026 bhgv
 * EN: Draw on a held and an interpolated exposure through the AS3 desktop.
 * RU: Рисовать на удерживаемой и интерполированной экспозициях в IDE AS3.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>


/* EN: Post a complete drag on the native canvas.
 * RU: Передать полный жест перетаскивания на штатном холсте. */
static void draw(int x, int y, int end_x, int end_y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = end_x;
    event.motion.y = end_y;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = end_x;
    event.button.y = end_y;
    post(&event);
}


/* EN: Check the real saved project for a sampled third frame with its motion flag.
 * RU: Проверить наличие выборки третьего кадра с флагом движения в сохранённой сцене. */
static int saved(int expected)
{
    char source[8192];
    FILE *file = fopen("Scene.svg", "r");
    if (!file)
    {
        return 0;
    }
    size_t size = fread(source, 1, sizeof(source) - 1, file);
    fclose(file);
    source[size] = '\0';
    const char *path = source;
    int total = 0;
    while ((path = strstr(path, "\nP|~|0|")) != NULL)
    {
        ++total;
        ++path;
    }
    return total == expected && strstr(source, "K|3|1\n") != NULL;
}


/* EN: Post the next gesture after the currently presented scene leaves the publication barrier.
 * RU: Передать следующий жест после выхода показанной сцены из барьера публикации. */
static Uint32 SDLCALL input(Uint32 delay, void *data)
{
    const uintptr_t action = (uintptr_t)data;
    (void)delay;
    switch (action)
    {
    case 1:
        draw(269, 178, 297, 198);
        break;
    case 2:
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 3:
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        break;
    case 4:
        draw(306, 179, 335, 199);
        break;
    case 5:
        draw(226, 184, 232, 173);
        break;
    case 8:
        draw(255, 188, 259, 203);
        break;
    case 6:
    case 10:
        if (saved(action == 6 ? 3 : 4))
        {
            return 0;
        }
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        return 800;
    case 7:
        draw(306, 179, 335, 199);
        if (!SDL_AddTimer(850, input, (void *)((uintptr_t)840 << 16 | 106U)))
        {
            exit(2);
        }
        break;
    case 9:
        draw(227, 485, 260, 516);
        break;
    default:
        click((int)(action >> 16), (int)(action & 65535U));
        break;
    }
    return 0;
}


/* EN: Queue a delayed button press or an action identified above.
 * RU: Отложить нажатие кнопки или одну из команд выше. */
static void post_after(int x, int y)
{
    const uintptr_t action = ((uintptr_t)x << 16) | (uintptr_t)y;
    if (!SDL_AddTimer(690, input, (void *)action))
    {
        exit(2);
    }
}


/* EN: Detect the blue handle or span on otherwise unpainted paper.
 * RU: Найти синюю ручку или дугу на свободном участке листа. */
static int pen_color(SDL_Renderer *renderer, int left, int top)
{
    for (int y = top; y < top + 14; ++y)
    {
        for (int x = left; x < left + 10; ++x)
        {
            const unsigned color = pixel(renderer, x, y);
            if ((color >> 16) + 35 < (color & 255))
            {
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Advance only after visible paint, timeline, selection or history state changes.
 * RU: Продолжать только после видимого изменения рисунка, таймлайна, инструмента либо истории. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;
    const unsigned paper = 0xf0f0f0;
    const unsigned paint = 0x245ac4;
    const unsigned rectangle = pixel(renderer, 283, 188);
    const unsigned ellipse = pixel(renderer, 320, 189);
    const unsigned tab = pixel(renderer, 650, 51);
    switch (phase)
    {
    case 0:
        if (pixel(renderer, 226, 144) != 0xe04444 || pixel(renderer, 488, 82) != 0xbfd9e8)
        {
            return;
        }
        post_after(620, 43);
        break;
    case 1:
        if (tab != 0xffcb71)
        {
            return;
        }
        post_after(533, 65);
        break;
    case 2:
        if (pixel(renderer, 324, 144) != 0x202020)
        {
            return;
        }
        post_after(112, 103);
        break;
    case 3:
        if (pixel(renderer, 102, 95) != 0xaed4f2)
        {
            return;
        }
        post_after(178, 61);
        break;
    case 4:
        if (pixel(renderer, 153, 55) != 0x30ceff)
        {
            return;
        }
        post_after(0, 1);
        break;
    case 5:
        if (rectangle != paint)
        {
            return;
        }
        post_after(0, 2);
        break;
    case 6:
        if (rectangle != paper)
        {
            return;
        }
        post_after(0, 3);
        break;
    case 7:
        if (rectangle != paint)
        {
            return;
        }
        puts("PASS AS3 drew directly on a held key and replayed the scene edit");
        post_after(536, 43);
        break;
    case 8:
        if (pixel(renderer, 488, 82) != 0xbfd9e8)
        {
            return;
        }
        post_after(545, 106);
        break;
    case 9:
        if (pixel(renderer, 488, 102) != 0xbfd9e8)
        {
            return;
        }
        post_after(840, 106);
        break;
    case 10:
        if (pixel(renderer, 869, 112) != 0xffcb71)
        {
            return;
        }
        post_after(0, 7);
        break;
    case 11:
        if (ellipse != paper || pixel(renderer, 869, 112) == 0xffcb71)
        {
            return;
        }
        post_after(620, 43);
        break;
    case 12:
        if (tab != 0xffcb71)
        {
            return;
        }
        post_after(548, 130);
        break;
    case 13:
        if (pixel(renderer, 548, 140) != 0x366e74)
        {
            return;
        }
        post_after(135, 103);
        break;
    case 14:
        if (pixel(renderer, 127, 95) != 0xaed4f2)
        {
            return;
        }
        post_after(0, 4);
        break;
    case 15:
        if (ellipse != paint)
        {
            return;
        }
        post_after(111, 77);
        break;
    case 16:
        if (pixel(renderer, 102, 71) != 0xaed4f2 || pixel(renderer, 236, 55) != 0xe9edf2)
        {
            return;
        }
        post_after(0, 5);
        break;
    case 17:
        if (!pen_color(renderer, 224, 172))
        {
            return;
        }
        post_after(0, 8);
        break;
    case 18:
        if (!pen_color(renderer, 237, 172) || !pen_color(renderer, 257, 194))
        {
            return;
        }
        post_after(177, 58);
        break;
    case 19:
        if (pen_color(renderer, 257, 194))
        {
            return;
        }
        post_after(0, 6);
        break;
    case 20:
        if (!saved(3))
        {
            return;
        }
        puts("PASS AS3 respected the layer lock, drew an ellipse and pen path on the sampled key, and saved the scene");
        post_after(965, 253);
        break;
    case 21:
        if (pixel(renderer, 938, 253) != 0x252b2e)
        {
            return;
        }
        post_after(779, 253);
        break;
    case 22:
        if (pixel(renderer, 488, 456) != 0xbfd9e8)
        {
            return;
        }
        post_after(112, 480);
        break;
    case 23:
        if (pixel(renderer, 102, 470) != 0xaed4f2)
        {
            return;
        }
        post_after(178, 437);
        break;
    case 24:
        if (pixel(renderer, 153, 435) != 0x30ceff)
        {
            return;
        }
        post_after(0, 9);
        break;
    case 25:
        if (pixel(renderer, 242, 503) != paint)
        {
            return;
        }
        post_after(965, 61);
        break;
    case 26:
        if (pixel(renderer, 938, 61) != 0x252b2e)
        {
            return;
        }
        post_after(850, 61);
        break;
    case 27:
        if (pixel(renderer, 431, 8) != 0x28554a)
        {
            return;
        }
        post_after(965, 61);
        break;
    case 28:
        if (pixel(renderer, 938, 61) != 0x252b2e)
        {
            return;
        }
        post_after(850, 93);
        break;
    case 29:
        if (pixel(renderer, 938, 61) == 0x252b2e)
        {
            return;
        }
        post_after(0, 10);
        break;
    case 30:
        if (!saved(4))
        {
            return;
        }
        puts("PASS AS3 drew directly in the MovieClip timeline and applied it to the original SVG");
        close_native_window(renderer);
        break;
    default:
        return;
    }
    fprintf(stderr, "AS3 scene art phase %d\n", phase);
    ++phase;
}


/* EN: Inspect and present each borrowed SDL frame through the real renderer.
 * RU: Проверить и показать каждый заимствованный кадр штатного рендера SDL. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    advance(renderer);
    present(renderer);
}

/* Copyright (c) 2026 bhgv
 * EN: Drive Brush or Pencil gestures, history and cancellation on the installed AS3 timeline.
 * RU: Проверить жесты кисти или карандаша, историю и отмену на таймлайне IDE AS3.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>
#include <sys/stat.h>

#ifdef SCENE_BRUSH
static const int tool_x = 112; /* EN/RU: Brush button / кнопка кисти. */
static const int highlight_x = 102; /* EN/RU: Brush highlight / подсветка кисти. */
#else
static const int tool_x = 136; /* EN/RU: Pencil button / кнопка карандаша. */
static const int highlight_x = 127; /* EN/RU: Pencil highlight / подсветка карандаша. */
#endif


/* EN: Send one stage press, release or dragged motion using device coordinates.
 * RU: Передать нажатие, отпускание или движение в координатах устройства. */
static void pointer(Uint32 type, int x, int y)
{
    SDL_Event event = {0};
    event.type = type;
    if (type == SDL_MOUSEMOTION)
    {
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x;
        event.motion.y = y;
    }
    else
    {
        event.button.button = SDL_BUTTON_LEFT;
        event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
        event.button.x = x;
        event.button.y = y;
    }
    post(&event);
}


/* EN: Detect Pencil-colored pixels close to a curve point on the neutral fill.
 * RU: Найти цвет карандаша рядом с точкой кривой на нейтральной заливке. */
static int blue(SDL_Renderer *renderer, int x, int y)
{
    for (int dy = -2; dy <= 2; ++dy)
    {
        for (int dx = -2; dx <= 2; ++dx)
        {
            unsigned color = pixel(renderer, x + dx, y + dy);
            if ((color >> 16) + 32 < (color & 255))
            {
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Wait for the real file owner to persist both Pencil shapes.
 * RU: Дождаться двух фигур карандаша в файле, записанном штатным владельцем. */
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
#ifdef SCENE_BRUSH
    int count = 0;
    const char *path = source;
    while ((path = strstr(path, "\nP|~|0|2382532|0|1|")) != NULL)
    {
        ++count;
        ++path;
    }
    return count == expected;
#else
    (void)expected;
    return strstr(source, "P|~|0|2382532|8|0|~|M") != NULL &&
        strstr(source, "P|~|0|2382532|0|1|~|M") != NULL;
#endif
}


/* EN: Queue captured pointer input after the current view settles.
 * RU: Передать захват указателя после подтверждения текущего вида. */
static Uint32 SDLCALL input(Uint32 delay, void *data)
{
    const uintptr_t action = (uintptr_t)data;
    (void)delay;
    switch (action)
    {
    case 1:
        pointer(SDL_MOUSEBUTTONDOWN, 260, 186);
#ifdef SCENE_BRUSH
        if (!SDL_AddTimer(1800, input, (void *)(uintptr_t)9))
        {
            exit(2);
        }
#else
        pointer(SDL_MOUSEMOTION, 272, 174);
        pointer(SDL_MOUSEMOTION, 287, 187);
        pointer(SDL_MOUSEMOTION, 306, 173);
        pointer(SDL_MOUSEBUTTONUP, 319, 194);
#endif
        break;
    case 9:
        pointer(SDL_MOUSEMOTION, 287, 187);
        break;
    case 7:
        pointer(SDL_MOUSEMOTION, 306, 173);
        pointer(SDL_MOUSEBUTTONUP, 319, 194);
        if (!SDL_AddTimer(1800, input, (void *)(uintptr_t)8))
        {
            exit(2);
        }
        break;
    case 2:
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 3:
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        break;
    case 4:
        pointer(SDL_MOUSEBUTTONDOWN, 260, 204);
        if (!SDL_AddTimer(650, input, (void *)(uintptr_t)10))
        {
            exit(2);
        }
        break;
    case 10:
        pointer(SDL_MOUSEMOTION, 302, 209);
        break;
    case 5:
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        pointer(SDL_MOUSEBUTTONUP, 302, 209);
        break;
    case 11:
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        return 1800;
    case 6:
    case 8:
        if (saved(action == 8 ? 1 : 2))
        {
            return 0;
        }
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        return 1800;
    default:
        click((int)(action >> 16), (int)(action & 65535U));
        break;
    }
    return 0;
}


/* EN: Send one delayed action or click, without blocking the SDL owner.
 * RU: Поставить отложенную команду или щелчок, не блокируя владельца SDL. */
static void after_paint(int x, int y)
{
    const uintptr_t action = ((uintptr_t)x << 16) | (uintptr_t)y;
    Uint32 delay = 800;
#if defined(SCENE_BRUSH) && defined(__riscv)
    if (action == 2 || action == 4)
    {
        /* EN/RU: Wait for the Save view after the file exists / дождаться вида после записи файла. */
        delay = 12000;
    }
#endif
    if (!SDL_AddTimer(delay, input, (void *)action))
    {
        exit(2);
    }
}


/* EN: Advance the replay only after each visible tool, path or history transition.
 * RU: Продолжать сценарий после отрисованной смены инструмента, контура или истории. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;
    static struct stat previous_save;
    switch (phase)
    {
    case 0:
        if (pixel(renderer, 488, 82) != 0xbfd9e8)
        {
            return;
        }
        after_paint(620, 43);
        break;
    case 1:
        if (pixel(renderer, 650, 51) != 0xffcb71)
        {
            return;
        }
        after_paint(528, 130);
        break;
    case 2:
        if (pixel(renderer, 528, 140) != 0x366e74)
        {
            return;
        }
        after_paint(tool_x, 126);
        break;
    case 3:
        if (pixel(renderer, highlight_x, 118) != 0xaed4f2)
        {
            return;
        }
        after_paint(0, 1);
        break;
    case 4:
        if (!blue(renderer, 287, 187))
        {
            return;
        }
#ifdef SCENE_BRUSH
        after_paint(0, 7);
        break;
    case 6:
        if (!saved(1))
        {
            return;
        }
#endif
        after_paint(0, 2);
        break;
    case 7:
        if (blue(renderer, 287, 187))
        {
            return;
        }
        after_paint(0, 3);
        break;
    case 8:
        if (!blue(renderer, 287, 187))
        {
            return;
        }
        after_paint(320, 204);
        break;
    case 9:
        if (!blue(renderer, 320, 204))
        {
            return;
        }
#ifdef SCENE_BRUSH
        after_paint(0, 6);
        break;
    case 10:
        if (!saved(2))
        {
            return;
        }
#endif
        after_paint(0, 4);
        break;
    case 11:
        if (!blue(renderer, 281, 207))
        {
            return;
        }
        after_paint(0, 5);
        break;
    case 12:
        if (blue(renderer, 281, 207))
        {
            return;
        }
        memset(&previous_save, 0, sizeof(previous_save));
        (void)stat("Scene.svg", &previous_save);
        after_paint(0, 11);
        break;
    case 13:
    {
        struct stat current_save;
        if (stat("Scene.svg", &current_save) != 0 ||
            (current_save.st_mtim.tv_sec == previous_save.st_mtim.tv_sec &&
                current_save.st_mtim.tv_nsec == previous_save.st_mtim.tv_nsec) || !saved(2))
        {
            return;
        }
        puts("PASS AS3 brush or pencil gesture, tap and cancellation on the timeline");
        close_native_window(renderer);
        break;
    }
    default:
        return;
    }
    fprintf(stderr, "AS3 timeline ink phase %d\n", phase);
    ++phase;
#ifdef SCENE_BRUSH
    if (phase == 5)
    {
        phase = 6;
    }
#else
    if (phase == 5)
    {
        phase = 7;
    }
    else if (phase == 10)
    {
        phase = 11;
    }
#endif
}


/* EN: Observe the borrowed SDL renderer and present each frame once.
 * RU: Проверить заимствованный рендерер SDL и показать каждый кадр один раз. */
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

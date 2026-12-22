/* Copyright (c) 2026 bhgv
 * EN: Check both protected timeline brush modes during capture and after a real SVG save.
 * RU: Проверить защитные режимы кисти таймлайна при захвате и после записи SVG.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>

enum { TrackY = 186, StartX = 255, EndX = 340 }; /* EN/RU: Window coordinates / координаты в окне. */
static int behind; /* EN/RU: Expect the old fill itself to be protected / защищать также старую заливку. */


/* EN: Post one horizontal brush contact in SDL window pixels.
 * RU: Передать один отсчёт горизонтального мазка в пикселях окна SDL. */
static void contact(Uint32 type, int x)
{
    SDL_Event event = {0};
    event.type = type;
    if (type == SDL_MOUSEMOTION)
    {
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x;
        event.motion.y = TrackY;
    }
    else
    {
        event.button.button = SDL_BUTTON_LEFT;
        event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
        event.button.x = x;
        event.button.y = TrackY;
    }
    post(&event);
}


/* EN: Detect the one new editable shape in the actual file owned by the IDE.
 * RU: Найти новую редактируемую фигуру в файле, который записала IDE. */
static int saved(void)
{
    char bytes[8192];
    FILE *source = fopen("Scene.svg", "r");
    if (source == NULL)
    {
        return 0;
    }
    const size_t count = fread(bytes, 1, sizeof(bytes) - 1, source);
    fclose(source);
    bytes[count] = 0;
    return strstr(bytes, "P|~|0|2382532|0|1|") != NULL;
}


/* EN: Post the next gesture independently from the renderer. Retry Save until adopted.
 * RU: Передать следующий жест вне рендера. Повторять Save до записи результата. */
static Uint32 SDLCALL input(Uint32 delay, void *data)
{
    const uintptr_t action = (uintptr_t)data;
    switch (action)
    {
    case 1:
        contact(SDL_MOUSEBUTTONDOWN, StartX);
        if (!SDL_AddTimer(1800, input, (void *)(uintptr_t)2))
        {
            exit(2);
        }
        break;
    case 2:
        contact(SDL_MOUSEMOTION, EndX);
        break;
    case 3:
        contact(SDL_MOUSEBUTTONUP, EndX);
        if (!SDL_AddTimer(1800, input, (void *)(uintptr_t)4))
        {
            exit(2);
        }
        break;
    case 4:
        if (!saved())
        {
            chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
            return delay;
        }
        break;
    default:
        click((int)(action >> 16), (int)(action & 65535U));
        break;
    }
    return 0;
}


/* EN: Queue a captured button or stroke action after the current view settles.
 * RU: Отложить кнопку или шаг мазка до принятия текущего вида. */
static void after_paint(int x, int y)
{
    const uintptr_t action = ((uintptr_t)x << 16) | (uintptr_t)y;
    Uint32 delay = 800;
#if defined(__riscv)
    if (action == 1)
    {
        delay = 8000;
    }
#endif
    if (!SDL_AddTimer(delay, input, (void *)action))
    {
        exit(2);
    }
}


/* EN: Fingerprint the selected mode caption, excluding the right-hand arrow.
 * RU: Сверить пиксели подписи режима, исключая стрелку справа. */
static Uint32 label(SDL_Renderer *renderer)
{
    const SDL_Rect region = {254, 53, 65, 16};
    unsigned char pixels[65 * 16 * 3];
    Uint32 sum = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, region.w * 3) == 0)
    {
        for (size_t i = 0; i < sizeof(pixels); i++)
        {
            sum = sum * 31 + pixels[i];
        }
    }
    return sum;
}


/* EN: Identify brush blue near the centerline, including antialiasing.
 * RU: Определить синий цвет кисти около осевой линии с учётом сглаживания. */
static int blue(SDL_Renderer *renderer, int x)
{
    for (int dy = -2; dy <= 2; dy++)
    {
        const unsigned color = pixel(renderer, x, TrackY + dy);
        if ((color >> 16) + 32 < (color & 255))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Advance after each rendered state, and inspect held pixels before releasing.
 * RU: Продолжать по видимым состояниям и проверить пиксели до отпускания. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;
    static Uint32 normal;
    static int left;
    static int right;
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
        if (pixel(renderer, 528, 140) != 0x366e74 || pixel(renderer, 330, 54) != 0xe2ebf6)
        {
            return;
        }
        left = 0;
        for (int x = StartX; x <= EndX; x++)
        {
            if (pixel(renderer, x, TrackY) == 0xe18437)
            {
                if (!left)
                {
                    left = x;
                }
                right = x;
            }
        }
        if (!left || right - left < 12)
        {
            return;
        }
        normal = label(renderer);
        after_paint(327, 59);
        break;
    case 3:
        if (pixel(renderer, 330, 99) != 0xf2f5fa)
        {
            return;
        }
        after_paint(327, behind ? 118 : 99);
        break;
    case 4:
        if (pixel(renderer, 330, 99) == 0xf2f5fa || label(renderer) == normal)
        {
            return;
        }
        after_paint(0, 1);
        break;
    case 5:
        if (!blue(renderer, left - 12) || !blue(renderer, right + 12) ||
            blue(renderer, left - 2) || blue(renderer, right + 2) ||
            blue(renderer, (left + right) / 2) == behind)
        {
            return;
        }
        puts("PASS AS3 timeline brush protected the intended regions before release");
        after_paint(0, 3);
        break;
    case 6:
        if (!saved())
        {
            return;
        }
        puts("PASS AS3 timeline brush saved a clipped vector outline");
        close_native_window(renderer);
        break;
    default:
        return;
    }
    fprintf(stderr, "AS3 timeline brush protection phase %d\n", phase);
    ++phase;
}


/* EN: Submit each real frame once after inspecting its pixels.
 * RU: Показать кадр штатным способом после проверки его пикселей. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    if (present == NULL)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        const char *mode = getenv("FVM_SCENE_BRUSH_MODE");
        behind = mode != NULL && !strcmp(mode, "behind");
    }
    advance(renderer);
    present(renderer);
}

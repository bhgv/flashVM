/* Copyright (c) 2026 bhgv
 * EN: Drive attach, stop, step and detach through the paired AS3 desktop.
 * RU: Проверить подключение, остановку, шаг и отключение через парный рабочий стол AS3.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>

static int stage;           /* Number of admitted replay transitions. */
static uint32_t first_stop; /* Visible location of the first external breakpoint. */


/* EN: Confirm the copied source from the platform clipboard, including the final newline.
 * RU: Сверить исходник в системном буфере обмена, включая завершающий перевод строки. */
static int copied(const char *expected)
{
    char *text = SDL_GetClipboardText();
    int matches = text && strcmp(text, expected) == 0;
    SDL_free(text);
    return matches;
}


/* EN: Return a raster fingerprint only while the external debugger is stopped.
 * RU: Прочитать отпечаток растера только при остановке внешнего отладчика. */
static uint32_t stopped(SDL_Renderer *renderer)
{
    enum { Width = 324, Height = 25 };
    const SDL_Rect region = {660, 7, Width, Height};
    unsigned char pixels[Width * Height * 3];
    uint32_t stamp = 0;
    if (pixel(renderer, 978, 15) != 0x395769 ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); ++byte)
    {
        stamp = 31 * stamp + pixels[byte];
    }
    return stamp;
}


/* EN: Advance the fixture only after the previous debugger action is visibly acknowledged.
 * RU: Продолжить только после отрисовки подтверждения предыдущей команды отладчика. */
static void advance(SDL_Renderer *renderer)
{
    uint32_t location;
    switch (stage)
    {
    case 0:
        if (pixel(renderer, 13, 94) != 0x30445b)
        {
            return;
        }
        click(25, 94);
        break;
    case 1:
        if (pixel(renderer, 85, 302) != 0x30445b)
        {
            return;
        }
        click(110, 302);
        break;
    case 2:
        if (pixel(renderer, 978, 15) != 0x335144)
        {
            return;
        }
        puts("PASS AS3 attached to the separately mounted FlashVM");
        chord(SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
        break;
    case 3:
        if (pixel(renderer, 797, 79) != 0x395769)
        {
            return;
        }
        chord(SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_CTRL);
        break;
    case 4:
        if (pixel(renderer, 797, 79) != 0x395769)
        {
            return;
        }
        select_all();
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 5:
        if (!copied("trace(42);"))
        {
            return;
        }
        puts("PASS AS3 copied the unexecuted embedded source before Start");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        break;
    case 6:
        first_stop = stopped(renderer);
        if (!first_stop)
        {
            return;
        }
        puts("PASS AS3 continued the attached FlashVM to its source breakpoint");
        chord(SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
        break;
    case 7:
        if (pixel(renderer, 797, 79) != 0x395769)
        {
            return;
        }
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 8:
        if (!copied("profileProbe(node);"))
        {
            return;
        }
        puts("PASS AS3 selected the exact attached breakpoint line");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        break;
    case 9:
        location = stopped(renderer);
        if (!location || location == first_stop)
        {
            return;
        }
        puts("PASS AS3 stepped the attached FlashVM to another source location");
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        break;
    case 10:
        if (stopped(renderer) || pixel(renderer, 978, 15) == 0x335144)
        {
            return;
        }
        puts("PASS AS3 detached the FlashVM and returned to the desktop");
        click(25, 61);
        break;
    case 11:
        if (pixel(renderer, 85, 187) != 0x30445b)
        {
            return;
        }
        click(110, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++stage;
}


/* EN: Replay on the same thread that owns the actual renderer.
 * RU: Выполнить сценарий в потоке владельца штатного растеризатора. */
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

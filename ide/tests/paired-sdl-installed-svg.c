/* Copyright (c) 2026 bhgv
 * EN: Recognize the installed desktop's first SVG frame and close its native window.
 * RU: Найти первый кадр SVG в установленном рабочем столе и закрыть штатное окно.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include "paired-sdl-installed-zoom.inc"
#include "paired-sdl-installed-timing.inc"


/* EN: Count the fixture fill and copy the first matching surface coordinate.
 * RU: Подсчитать пиксели заливки и скопировать координаты первого совпадения. */
static int painted_document(SDL_Renderer *renderer, int *x, int *y)
{
    enum { Width = 700, Height = 424 };
    const SDL_Rect region = {100, 54, Width, Height};
    static unsigned char pixels[Width * Height * 3]; /* Used on the SDL owner thread. */
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    size_t matches = 0;
    for (size_t i = 0; i < sizeof(pixels); i += 3)
    {
        if (pixels[i] == 0xe1 && pixels[i + 1] == 0x84 && pixels[i + 2] == 0x37)
        {
            if (!matches)
            {
                *x = region.x + (int)(i / 3 % Width);
                *y = region.y + (int)(i / 3 / Width);
            }
            ++matches;
        }
    }
    return (int)matches;
}


/* EN: Present the actual frame before acknowledging the check and posting native close.
 * RU: Показать кадр, подтвердить проверку и запросить штатное закрытие окна. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *); /* Next SDL implementation. */
    static int done; /* Only one close per player process. */
    if (!present_real)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (!present_real)
        {
            exit(2);
        }
    }
    int x = 0, y = 0;
    const int painted = done ? 0 : painted_document(renderer, &x, &y);
    present_real(renderer);
    if (painted <= 1000)
    {
        return;
    }
    if (getenv("FVM_INSTALLED_TIMING") ? installed_series(painted) :
        (!getenv("FVM_INSTALLED_GESTURES") || installed_zoom(painted, x, y)))
    {
        puts("PASS installed SVG painted");
        fflush(stdout);
        done = 1;
        close_native_window(renderer);
    }
}

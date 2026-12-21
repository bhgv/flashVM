/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 crash report using visible source, page, clipboard and close controls.
 * RU: Проверить через видимые команды исходник, страницы, копирование и закрытие отчёта AS3.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

static int step; /* Current replay point / текущая позиция сценария. */
static unsigned long original; /* Painted report fingerprint / отпечаток кадра отчёта. */
static unsigned long second; /* Painted second page fingerprint / отпечаток второй страницы. */


/* EN: Distinguish the report, its source excerpt and subsequent pages.
 * RU: Различить отчёт, фрагмент исходника и другие страницы. */
static unsigned long body(SDL_Renderer *renderer)
{
    const SDL_Rect region = {141, 96, 691, 230};
    static unsigned char pixels[691 * 230 * 3];
    unsigned long result = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 691 * 3) != 0)
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(pixels); ++i)
    {
        result = result * 31 + pixels[i];
    }
    return result;
}


/* EN: Replay one UI operation per confirmed presentation.
 * RU: Выполнить одну операцию после подтверждения её представления. */
static void replay(SDL_Renderer *renderer)
{
    char *clipboard;
    int complete;
    int title_y;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 131, 56) != 0x26374a)
        {
            return;
        }
        original = body(renderer);
        click(200, 116);
        break;
    case 1:
        for (title_y = 95; title_y < 180; ++title_y)
        {
            if (pixel(renderer, 860, title_y) == 0x6ba3be)
            {
                break;
            }
        }
        if (title_y == 180 || original == body(renderer))
        {
            return;
        }
        puts("PASS AS3 opened the selected crash source line in a separate window");
        click(265 + title_y - 100, title_y + 28);
        break;
    case 2:
        if (original != body(renderer))
        {
            return;
        }
        click(287, 505);
        break;
    case 3:
        second = body(renderer);
        if (second == original)
        {
            return;
        }
        click(540, 505);
        break;
    case 4:
        clipboard = SDL_GetClipboardText();
        complete = clipboard != NULL && strstr(clipboard, "Synthetic FlashVM report") != NULL &&
            strstr(clipboard, "Crash source copy tail") != NULL && strlen(clipboard) > 3700;
        SDL_free(clipboard);
        if (!complete)
        {
            return;
        }
        puts("PASS AS3 copied the full report from its second page");
        click(663, 505);
        break;
    case 5:
        if (pixel(renderer, 131, 56) == 0x26374a)
        {
            return;
        }
        close_native_window(renderer);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN/RU: Inspect the native back buffer before showing it / проверить буфер до показа. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *);
    if (present_real == NULL)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (present_real == NULL)
        {
            exit(2);
        }
    }
    replay(renderer);
    present_real(renderer);
}

/* Copyright (c) 2026 bhgv
 * EN: Edit, save, color and close a multi-part AS3 draft through SDL.
 * RU: Изменить, сохранить, подсветить и закрыть исходник AS3 из нескольких частей через SDL.
 */
#define _GNU_SOURCE /* SDL interposition / Перехват SDL. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

static const char suffix[] = "// правка 🚀"; /* EN/RU: Exact committed UTF-8 / точное сохранение UTF-8. */


/* EN: Check the real file, which includes the original multi-part body before this suffix.
 * RU: Проверить рабочий файл, перед концом которого находится исходный текст из нескольких частей. */
static int saved(const char *ending)
{
    FILE *file = fopen("Draft.as3", "rb");
    const size_t size = strlen(ending);
    char tail[sizeof(suffix) - 1];
    if (file == NULL)
    {
        return 0;
    }
    int exact = size <= sizeof(tail) && fseek(file, -(long)size, SEEK_END) == 0 &&
        fread(tail, 1, size, file) == size && !memcmp(tail, ending, size);
    fclose(file);
    return exact;
}


/* EN: Require visible keyword ink on the saved draft, outside the title and toolbars.
 * RU: Дождаться видимой подсветки ключевых слов сохранённого черновика вне заголовка и полок. */
static int keyword(SDL_Renderer *renderer)
{
    const SDL_Rect region = {290, 37, 90, 142};
    unsigned char pixels[90 * 142 * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 90 * 3) != 0)
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(pixels); i += 3)
    {
        if (pixels[i] >= 100 && pixels[i] < 180 && pixels[i + 1] + 30 < pixels[i] &&
            pixels[i] + 20 < pixels[i + 2])
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Locate the selected popup row inside the code viewport.
 * RU: Найти выделенную строку списка внутри области кода. */
static int choice(SDL_Renderer *renderer)
{
    for (int y = 44; y < 236; ++y)
    {
        if (pixel(renderer, 410, y) == 0xaed4f2 && pixel(renderer, 429, y) == 0xaed4f2)
        {
            return y + 3;
        }
    }
    return 0;
}


/* EN: Locate the clamped context menu by its solid bottom edge.
 * RU: Найти вписанное контекстное меню по сплошной нижней границе. */
static int context_menu(SDL_Renderer *renderer, int *left, int *top)
{
    enum { Width = 240, Height = 216 };
    const SDL_Rect region = {250, 25, Width, Height};
    unsigned char data[Width * Height * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, data, Width * 3) != 0)
    {
        return 0;
    }
    for (int y = 27; y < Height; ++y)
    {
        int span = 0;
        for (int x = 0; x < Width; ++x)
        {
            const unsigned char *rgb = data + (y * Width + x) * 3;
            if (rgb[0] == 0x29 && rgb[1] == 0x3d && rgb[2] == 0x53)
            {
                ++span;
            }
            else
            {
                if ((span == 159 || span == 160) &&
                    pixel(renderer, region.x + x - 5, region.y + y - 25) == 0x293d53)
                {
                    *left = region.x + x - span;
                    *top = region.y + y - 25;
                    return 1;
                }
                span = 0;
            }
        }
    }
    return 0;
}


/* EN: Use ordinary editor input, verify disk adoption, and close through the native window.
 * RU: Ввести текст штатно, проверить сохранение и закрыть через нативное окно. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    int menu_x, menu_y;
    int picked = phase >= 3 && phase <= 7 ? choice(renderer) : 0;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    if (phase == 0 && source_visible(renderer, 300, 23))
    {
        ++phase;
        click(344, 44);
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_CTRL);
        type_text(suffix);
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    }
    else if (phase == 1 && saved(suffix))
    {
        ++phase;
        puts("PASS AS3 saved a multi-part draft with a supplementary character");
        fflush(stdout);
        click(344, 44);
        chord(SDLK_HOME, SDL_SCANCODE_HOME, KMOD_CTRL);
    }
    else if (phase == 2 && keyword(renderer))
    {
        ++phase;
        puts("PASS AS3 painted the saved multi-part draft");
        fflush(stdout);
        click(344, 44);
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_CTRL);
        type_text("\nrow0");
        chord(SDLK_SPACE, SDL_SCANCODE_SPACE, KMOD_CTRL);
    }
    else if (phase == 3 && picked && pixel(renderer, 425, 239) == 0x35526b)
    {
        ++phase;
        context_click(410, picked);
    }
    else if (phase == 4 && context_menu(renderer, &menu_x, &menu_y))
    {
        ++phase;
        click(menu_x + 8, menu_y + 10);
    }
    else if (phase == 5 && !picked)
    {
        ++phase;
        puts("PASS AS3 selected a local completion from its context menu");
        fflush(stdout);
        type_text("\nArray.pu");
    }
    else if (phase == 6 && picked)
    {
        ++phase;
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    }
    else if (phase == 7 && saved("\nArray.push"))
    {
        ++phase;
        puts("PASS AS3 selected an automatically opened API completion with the keyboard");
        fflush(stdout);
        close_native_window(renderer);
    }
    present(renderer);
}

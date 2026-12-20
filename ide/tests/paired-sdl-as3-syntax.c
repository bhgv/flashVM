/* Copyright (c) 2026 bhgv
 * EN: Check real source colors, stale suggestions and keyboard completion through SDL.
 * RU: Проверить подсветку, сброс устаревших подсказок и дополнение через SDL.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <sys/stat.h>

static int step; /* Number of admitted replay transitions. */


/* EN: Look for one exact presentation color inside the workspace raster.
 * RU: Найти указанный цвет в растре рабочей области. */
static int has_color(SDL_Renderer *renderer, unsigned int color)
{
    enum { Width = 820, Height = 470 };
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread raster sample. */
    const SDL_Rect region = {80, 52, Width, Height};
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        unsigned int value = ((unsigned int)pixels[byte] << 16) |
            ((unsigned int)pixels[byte + 1] << 8) | pixels[byte + 2];
        if (value == color)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Choose an entry of the visible Symbols menu and discard an earlier clipboard sample.
 * RU: Выбрать пункт видимого меню имён и удалить старый образец буфера. */
static void symbol_menu(int row)
{
    SDL_SetClipboardText("");
    click(961, 285);
    click(772, 287 + row * 32);
}


/* EN: Read the actual editor selection, retrying while the worker still has the request.
 * RU: Сверить выделение редактора с повтором, пока поток обрабатывает запрос. */
static int selected_word(const char *expected)
{
    char *text = SDL_GetClipboardText();
    int match = text != NULL && !strcmp(text, expected);
    SDL_free(text);
    if (!match)
    {
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    return match;
}


/* EN: Drive one transition once the preceding editor state has been painted.
 * RU: Выполнить один переход после отрисовки предыдущего состояния редактора. */
static void advance(SDL_Renderer *renderer)
{
    int x, y;
    struct stat saved_file;
    const int suggestion = has_color(renderer, 0x35526b);
    switch (step)
    {
    case 0:
        if (pixel(renderer, 13, 61) != 0x30445b)
        {
            return;
        }
        click(25, 61);
        break;
    case 1:
        if (pixel(renderer, 85, 61) != 0x30445b || pixel(renderer, 225, 58) != 0x293d53)
        {
            return;
        }
        click(110, 63);
        break;
    case 2:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/lexical.as3", 0);
        break;
    case 3:
        if (!title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y) ||
            !has_color(renderer, 0xd5a7f2) || !has_color(renderer, 0x82bded))
        {
            return;
        }
        puts("PASS AS3 colored keyword and number ranges from the generated scanner");
        click(x + 24, y + 23);
        select_all();
        type_text("// 🚀 var alpine draft\n");
        type_text("var alpha:int = 17;\n");
        type_text("var alpine:int = 5;\n");
        type_text("al");
        chord(SDLK_SPACE, SDL_SCANCODE_SPACE, KMOD_CTRL);
        break;
    case 4:
        if (!suggestion)
        {
            return;
        }
        type_text("x");
        break;
    case 5:
        if (suggestion)
        {
            return;
        }
        puts("PASS AS3 dropped suggestions after an edit to the source draft");
        chord(SDLK_BACKSPACE, SDL_SCANCODE_BACKSPACE, KMOD_NONE);
        chord(SDLK_SPACE, SDL_SCANCODE_SPACE, KMOD_CTRL);
        break;
    case 6:
        if (!suggestion)
        {
            return;
        }
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        break;
    case 7:
        if (suggestion)
        {
            return;
        }
        puts("PASS AS3 inserted the second lexical suggestion in the draft");
        symbol_menu(0);
        break;
    case 8:
        if (!suggestion || !selected_word("alpine"))
        {
            return;
        }
        symbol_menu(4);
        break;
    case 9:
        if (!selected_word("alpha"))
        {
            return;
        }
        symbol_menu(7);
        break;
    case 10:
        if (!selected_word("alpine"))
        {
            return;
        }
        puts("PASS AS3 selected the previous declaration and restored the original one");
        symbol_menu(1);
        break;
    case 11:
        if (!suggestion)
        {
            return;
        }
        type_text("foundUse\n");
        type_text("include \"./parts/../other.as3\";");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        break;
    case 12:
        if (suggestion || stat("lexical.as3", &saved_file) != 0 || saved_file.st_size != 105)
        {
            return;
        }
        click(961, 61);
        break;
    case 13:
        if (pixel(renderer, 668, 52) != 0x293d53)
        {
            click(961, 61);
            return;
        }
        click(772, 159);
        break;
    case 14:
        if (!title(renderer, 0x4b657d, &x, &y) || y < 300 || !source_visible(renderer, x, y))
        {
            return;
        }
        click(x + 24, y + 28);
        select_all();
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 15:
        if (!selected_word("var included:int = 1;"))
        {
            select_all();
            return;
        }
        type_text("include \"middle.as3\";\n");
        type_text("remoteMark");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        break;
    case 16:
        if (stat("other.as3", &saved_file) != 0 || saved_file.st_size != 32)
        {
            return;
        }
        puts("PASS AS3 opened the included source in a separate editor");
        SDL_SetClipboardText("");
        click(961, 61);
        break;
    case 17:
        if (pixel(renderer, 668, 52) != 0x293d53)
        {
            click(961, 61);
            return;
        }
        click(772, 191);
        break;
    case 18:
        if (!selected_word("remoteMark"))
        {
            return;
        }
        type_text("foundAcross");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        break;
    case 19:
        if (stat("last.as3", &saved_file) != 0 || saved_file.st_size != 28)
        {
            return;
        }
        puts("PASS AS3 found a transitive match through a cyclic include graph");
        SDL_SetClipboardText("");
        click(961, 61);
        break;
    case 20:
    case 23:
        if (pixel(renderer, 668, 52) != 0x293d53)
        {
            click(961, 61);
            return;
        }
        click(772, 191);
        break;
    case 21:
        if (pixel(renderer, 104, 8) != 0x30445b)
        {
            return;
        }
        click(154, 16);
        break;
    case 22:
        if (pixel(renderer, 104, 8) == 0x30445b)
        {
            return;
        }
        click(961, 61);
        break;
    case 24:
        if (!selected_word("foundAcross"))
        {
            return;
        }
        type_text("matched");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        break;
    case 25:
        if (stat("src/nested/isolated.as3", &saved_file) != 0 || saved_file.st_size != 22)
        {
            return;
        }
        puts("PASS AS3 cancelled the tree walk and found an unlinked nested file");
        click(25, 61);
        break;
    case 26:
        if (pixel(renderer, 85, 187) != 0x30445b || pixel(renderer, 225, 58) != 0x293d53)
        {
            return;
        }
        click(110, 187);
        break;
    default:
        return;
    }
    ++step;
}


/* EN: Replay against the real back buffer immediately before SDL presents it.
 * RU: Выполнить сценарий по реальному буферу перед показом SDL. */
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

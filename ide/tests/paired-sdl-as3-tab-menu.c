/* Copyright (c) 2026 bhgv
 * EN: Drive the left source tab menu through the installed SDL desktop.
 * RU: Проверить левое меню вкладок в установленном рабочем столе SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

/* EN: Copy from the visible editor, clearing previous replies.
 * RU: Скопировать текст видимого редактора, очистив прежний ответ. */
static void request_source(void)
{
    click(365, 113);
    SDL_SetClipboardText("");
    select_all();
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}

/* EN: Check the full text of the current editor.
 * RU: Проверить полный текст текущего редактора. */
static int copied_source(const char *expected)
{
    char *text = SDL_GetClipboardText();
    int matches = text && !strcmp(text, expected);
    SDL_free(text);
    return matches;
}

/* EN: Recognize the left menu row without using its hover state.
 * RU: Узнать строку левого меню независимо от наведения указателя. */
static int menu_row(SDL_Renderer *renderer, int y)
{
    const unsigned color = pixel(renderer, 350, y);
    return color == 0xf6f9fc || color == 0xe9f3fb;
}

/* EN: Use three project sources, one dirty, and replay both close responses.
 * RU: Использовать три исходника проекта и проверить оба ответа на закрытие черновика. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;
    const unsigned selected = 0xb7d9e7;
    const unsigned idle = 0x53616b;
    const unsigned first = pixel(renderer, 211, 44);
    const unsigned second = pixel(renderer, 319, 44);
    const unsigned third = pixel(renderer, 425, 44);
    const int dialog = pixel(renderer, 660, 283) == 0x293d53;
    const int confirm = pixel(renderer, 870, 52) == 0x293d53;
    const unsigned trigger = pixel(renderer, 106, 44);
    const int menu_ready = trigger == 0xf6f9fc || trigger == 0xe9f3fb;
    const char *bump = "package tools { public function bump(x:Number):Number { return x + 1; } }";
    const char *draft = "package tools { public function scale(x:Number):Number { return x * 2; } }\n// draft";
    switch (phase)
    {
    case 0:
        if (!source_visible(renderer, 172, 12))
        {
            return;
        }
        chord(SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
        break;
    case 1:
        if (pixel(renderer, 129, 302) != 0x15642d)
        {
            return;
        }
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        break;
    case 2:
        if (!dialog)
        {
            return;
        }
        submit_path("/tools/scale.as3", 1);
        break;
    case 3:
        if (dialog || first != idle || third != selected || !source_visible(renderer, 300, 65))
        {
            return;
        }
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        break;
    case 4:
        if (!dialog)
        {
            return;
        }
        submit_path("/tools/bump.as3", 1);
        break;
    case 5:
        if (dialog || !menu_ready || first != idle || second != idle || third != selected)
        {
            return;
        }
        click(115, 51);
        break;
    case 6:
        if (!menu_row(renderer, 77))
        {
            return;
        }
        click(159, 77);
        break;
    case 7:
        if (confirm || !menu_ready || menu_row(renderer, 77) || first != selected || second != idle || third != idle)
        {
            return;
        }
        click(115, 51);
        break;
    case 8:
        if (!menu_row(renderer, 132))
        {
            return;
        }
        click(159, 132);
        break;
    case 9:
        if (first != idle || second != idle || third != selected)
        {
            return;
        }
        request_source();
        break;
    case 10:
        if (!copied_source(bump))
        {
            request_source();
            return;
        }
        puts("PASS left menu closed and reopened the current tab from disk");
        click(319, 44);
        break;
    case 11:
        if (second != selected || !source_visible(renderer, 300, 65))
        {
            return;
        }
        click(365, 113);
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_CTRL);
        type_text("\n// draft");
        click(211, 44);
        break;
    case 12:
        if (!menu_ready || first != selected || second != idle || third != idle)
        {
            return;
        }
        click(115, 51);
        break;
    case 13:
        if (!menu_row(renderer, 104))
        {
            return;
        }
        click(159, 104);
        break;
    case 14:
        if (!confirm)
        {
            return;
        }
        click(775, 119);
        break;
    case 15:
        if (confirm || first != selected || second != idle || third != idle)
        {
            return;
        }
        click(319, 44);
        break;
    case 16:
        if (second != selected)
        {
            return;
        }
        request_source();
        break;
    case 17:
        if (!copied_source(draft))
        {
            request_source();
            return;
        }
        puts("PASS cancel kept the selected tab, all peers and the dirty draft");
        click(211, 44);
        break;
    case 18:
        if (!menu_ready || first != selected)
        {
            return;
        }
        click(115, 51);
        break;
    case 19:
        if (!menu_row(renderer, 104))
        {
            return;
        }
        click(159, 104);
        break;
    case 20:
        if (!confirm)
        {
            return;
        }
        click(630, 119);
        break;
    case 21:
        if (confirm || !menu_ready || first != selected || second != selected || third != selected)
        {
            return;
        }
        puts("PASS close others retired both peers after discard");
        click(115, 51);
        break;
    case 22:
        if (!menu_row(renderer, 132))
        {
            return;
        }
        click(159, 132);
        break;
    case 23:
        if (first != idle || second != selected || third != selected)
        {
            return;
        }
        request_source();
        break;
    case 24:
        if (!copied_source(bump))
        {
            request_source();
            return;
        }
        puts("PASS reopen followed closure order and restored the last file from disk");
        close_native_window(renderer);
        break;
    default:
        return;
    }
    fprintf(stderr, "AS3 source tab menu phase %d\n", phase++);
}

/* EN: Replay one admitted transition at a time on the renderer owner.
 * RU: Воспроизвести по одному подтверждённому переходу на потоке отрисовки. */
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

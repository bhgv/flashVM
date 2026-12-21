/* Copyright (c) 2026 bhgv
 * EN: Drive root layer and key authoring with a nested bitmap and a clip definition.
 * RU: Редактировать корневой слой и ключ с вложенным растром и определением клипа.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>
#include <unistd.h>


/* EN: Move a key from frame two to frame three through the real stage capture.
 * RU: Перенести ключ со второго кадра на третий через штатный захват сцены. */
static void move_key(void)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = 527;
    event.button.y = 125;
    post(&event);
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = 547;
    event.motion.y = 125;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = 547;
    event.button.y = 125;
    post(&event);
}


/* EN: Let the acknowledged scene leave the publish barrier before posting input.
 * RU: Дождаться выхода сцены из барьера публикации перед отправкой ввода. */
static Uint32 SDLCALL edit_input(Uint32 interval, void *data)
{
    const uintptr_t target = (uintptr_t)data;
    (void)interval;
    if (target == 0)
    {
        move_key();
    }
    else
    {
        click((int)(target >> 16), (int)(target & 65535U));
    }
    return 0;
}


/* EN: Queue a delayed pixel click, or the drag if both coordinates are zero.
 * RU: Отложить щелчок по указанным пикселям либо перенос при нулевых координатах. */
static void after_paint(int x, int y)
{
    const uintptr_t target = ((uintptr_t)x << 16) | (uintptr_t)y;
    if (!SDL_AddTimer(220, edit_input, (void *)target))
    {
        fprintf(stderr, "AS3 mixed scene input: %s\n", SDL_GetError());
        exit(2);
    }
}


/* EN: Observe a confirmed Stop flag at a frame column before dragging.
 * RU: Дождаться отображения подтверждённой остановки перед переносом ключа. */
static int stop_mark(SDL_Renderer *renderer, int x)
{
    for (int y = 125; y <= 145; ++y)
    {
        if (pixel(renderer, x, y) == 0xf2bc68)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Queue the next edit only when the owning renderer shows the expected state.
 * RU: Отправить следующую правку после появления ожидаемого состояния в SDL. */
static void advance(SDL_Renderer *renderer)
{
    static int phase; /* EN/RU: Last requested replay step / последний шаг сценария. */
    const unsigned int actor = pixel(renderer, 226, 144);
    const unsigned int menu = pixel(renderer, 938, 125);
    switch (phase)
    {
    case 0:
        if (actor != 0xe04444 || pixel(renderer, 488, 82) != 0xbfd9e8)
        {
            return;
        }
        after_paint(545, 106);
        break;
    case 1:
        if (pixel(renderer, 488, 102) != 0xbfd9e8)
        {
            return;
        }
        after_paint(755, 106);
        break;
    case 2:
        if (actor != 0xf0f0f0 || pixel(renderer, 769, 113) != 0x242b2f)
        {
            return;
        }
        after_paint(755, 106);
        break;
    case 3:
        if (actor != 0xe04444 || pixel(renderer, 769, 113) != 0xffcb71)
        {
            return;
        }
        puts("PASS AS3 selected and toggled the root Actor layer");
        after_paint(620, 43);
        break;
    case 4:
        if (pixel(renderer, 650, 51) != 0xffcb71 || pixel(renderer, 523, 59) != 0x324b61)
        {
            return;
        }
        after_paint(533, 65);
        break;
    case 5:
        if (pixel(renderer, 324, 144) != 0x202020 || pixel(renderer, 583, 82) != 0x324b61)
        {
            return;
        }
        after_paint(965, 125);
        break;
    case 6:
        if (menu != 0x252b2e)
        {
            return;
        }
        after_paint(855, 157);
        break;
    case 7:
        if (menu != 0x252b2e || pixel(renderer, 849, 236) != 0x252b2e)
        {
            return;
        }
        after_paint(850, 189);
        break;
    case 8:
        if (menu == 0x252b2e || pixel(renderer, 324, 144) != 0x202020 || !stop_mark(renderer, 527))
        {
            return;
        }
        after_paint(0, 0);
        break;
    case 9:
        if (pixel(renderer, 547, 125) != 0x366e74 || pixel(renderer, 324, 144) != 0x202020 ||
            !stop_mark(renderer, 547) || stop_mark(renderer, 527))
        {
            return;
        }
        puts("PASS AS3 retimed the Actor key with raster artwork and its Stop flag");
        after_paint(506, 65);
        break;
    case 10:
        if (actor != 0xe04444 || pixel(renderer, 527, 125) != 0x366e74)
        {
            return;
        }
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 11:
        if (pixel(renderer, 324, 144) != 0x202020)
        {
            return;
        }
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        break;
    case 12:
        if (actor != 0xe04444)
        {
            return;
        }
        puts("PASS AS3 undid and redid the mixed key move");
        after_paint(967, 20);
        break;
    case 13:
        if (pixel(renderer, 938, 21) != 0x252b2e)
        {
            return;
        }
        after_paint(847, 84);
        break;
    case 14:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/Edited.svg", 1);
        break;
    case 15:
        if (pixel(renderer, 660, 283) == 0x293d53 || access("Edited.svg", F_OK) != 0)
        {
            return;
        }
        close_native_window(renderer);
        break;
    default:
        return;
    }
    fprintf(stderr, "AS3 mixed keys phase %d\n", phase);
    ++phase;
}


/* EN: Check the real SDL compositor before passing the call through unchanged.
 * RU: Проверить штатный компоновщик SDL перед передачей вызова показа. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *); /* EN/RU: SDL entry point / функция SDL. */
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    advance(renderer);
    present(renderer);
}

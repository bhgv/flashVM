/* Copyright (c) 2026 bhgv
 * EN: Check projected adjacent artwork and playback on the installed AS3 desktop.
 * RU: Проверить вид соседних кадров и проигрывание в установленной IDE AS3.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

enum
{
    Paper = 0xf0f0f0,        /* EN/RU: Held backdrop / неизменный фон. */
    PreviousInk = 0xe7bec3,  /* EN/RU: Warm tint on paper / тёплая калька на фоне. */
    NextInk = 0xb6cee6,      /* EN/RU: Cool tint on paper / холодная калька на фоне. */
    Ready = 0x324b61,        /* EN/RU: Available control / доступная кнопка. */
    Active = 0x366e74,       /* EN/RU: Engaged control / включённая кнопка. */
    Disabled = 0x26374a     /* EN/RU: Unavailable control / недоступная кнопка. */
};


/* EN: Sample the caller's SDL renderer and queue input after the composition and controls agree.
 * RU: Проверить рисунок и кнопки в SDL-рендерере вызывающего кода и поставить ввод в очередь. */
static void advance(SDL_Renderer *renderer)
{
    static int phase; /* EN/RU: Number of observed transitions / число подтверждённых переходов. */
    if (phase == 0 && pixel(renderer, 555, 51) == 0xffcb71)
    {
        click(620, 43);
    }
    else if (phase == 1 && pixel(renderer, 650, 51) == 0xffcb71 &&
             pixel(renderer, 497, 59) == Disabled && pixel(renderer, 523, 59) == Ready &&
             pixel(renderer, 226, 144) == 0xe04444)
    {
        click(533, 65);
    }
    else if (phase == 2 && pixel(renderer, 497, 59) == Ready &&
             pixel(renderer, 226, 144) == Paper && pixel(renderer, 324, 144) == 0x202020)
    {
        click(606, 65);
    }
    else if (phase == 3 && pixel(renderer, 595, 59) == Active &&
             pixel(renderer, 226, 144) == PreviousInk && pixel(renderer, 361, 144) == NextInk &&
             pixel(renderer, 361, 132) == Paper && pixel(renderer, 208, 190) == Paper &&
             pixel(renderer, 294, 144) == 0x229955 && pixel(renderer, 324, 144) == 0x202020 &&
             pixel(renderer, 327, 168) == Paper)
    {
        puts("PASS AS3 showed adjacent vector and nested bitmap with transparent edges over an opaque backdrop");
        click(567, 65);
    }
    else if (phase == 4 && pixel(renderer, 548, 59) == Active &&
             pixel(renderer, 226, 144) == Paper && pixel(renderer, 361, 144) == Paper &&
             pixel(renderer, 294, 144) == 0x229955 && pixel(renderer, 324, 144) == 0x202020)
    {
        puts("PASS AS3 hid only the adjacent artwork while playing");
    }
    else if (phase == 5 && pixel(renderer, 523, 59) == Disabled &&
             pixel(renderer, 548, 59) == Ready && pixel(renderer, 595, 59) == Active &&
             pixel(renderer, 361, 144) == PreviousInk)
    {
        puts("PASS AS3 restored onion skin when playback reached the last frame");
        click(606, 65);
    }
    else if (phase == 6 && pixel(renderer, 595, 59) == Ready && pixel(renderer, 361, 144) == Paper)
    {
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 onion phase %d\n", phase);
    fflush(stdout);
    ++phase;
}


/* EN: Inspect the frame on the owning SDL thread before forwarding the presentation.
 * RU: Проверить кадр на потоке владельца SDL перед передачей вызова показа. */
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

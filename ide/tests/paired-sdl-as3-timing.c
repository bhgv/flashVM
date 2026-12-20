/* Copyright (c) 2026 bhgv
 * EN: Edit the current label, frame rate and duration through the installed AS3 shelf.
 * RU: Изменить метку, частоту и длину через полку установленной IDE AS3.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


/* EN: Wait for the shelf, dialog and dismissal before advancing each field.
 * RU: Дождаться полки, диалога и его закрытия при правке каждого поля. */
static void advance(SDL_Renderer *renderer)
{
    static int phase; /* EN/RU: Next UI transition / следующий переход интерфейса. */
    const int prompt = pixel(renderer, 660, 283) == 0x293d53;
    const int menu = pixel(renderer, 938, 285) == 0x252b2e;
    const char *values[] = {"Launch", "24", "17"};
    if (phase < 9)
    {
        const int field = phase / 3;
        if (phase % 3 == 0)
        {
            if (prompt || menu || pixel(renderer, 226, 144) != 0xe04444)
            {
                return;
            }
            click(965, 285);
        }
        else if (phase % 3 == 1)
        {
            if (!menu)
            {
                return;
            }
            click(field == 1 ? 870 : 755, field == 2 ? 317 : 285);
        }
        else
        {
            if (!prompt)
            {
                return;
            }
            submit_path(values[field], 1);
        }
    }
    else if (phase == 9 && !prompt)
    {
        click(965, 253);
    }
    else if (phase == 10 && pixel(renderer, 938, 253) == 0x252b2e)
    {
        click(880, 253);
    }
    else if (phase == 11 && pixel(renderer, 938, 253) != 0x252b2e && pixel(renderer, 488, 456) == 0xbfd9e8)
    {
        click(965, 221);
    }
    else if (phase == 12 && pixel(renderer, 938, 221) == 0x252b2e)
    {
        click(760, 221);
    }
    else if (phase == 13 && prompt)
    {
        submit_path("Inside", 1);
    }
    else if (phase == 14 && !prompt)
    {
        click(965, 221);
    }
    else if (phase == 15 && pixel(renderer, 938, 221) == 0x252b2e)
    {
        click(870, 221);
    }
    else if (phase == 16 && prompt)
    {
        submit_path("6", 1);
    }
    else if (phase == 17 && !prompt)
    {
        click(965, 61);
    }
    else if (phase == 18 && pixel(renderer, 938, 61) == 0x252b2e)
    {
        click(850, 61);
    }
    else if (phase == 19 && pixel(renderer, 431, 8) == 0x28554a)
    {
        click(965, 61);
    }
    else if (phase == 20 && pixel(renderer, 938, 61) == 0x252b2e)
    {
        click(850, 93);
    }
    else if (phase == 21 && !prompt && pixel(renderer, 226, 144) == 0xe04444)
    {
        click(967, 20);
    }
    else if (phase == 22 && pixel(renderer, 765, 257) == 0x252b2e)
    {
        click(847, 84);
    }
    else if (phase == 23 && prompt)
    {
        submit_path("/Edited.svg", 1);
    }
    else if (phase == 24 && !prompt && access("Edited.svg", F_OK) == 0)
    {
        puts("PASS AS3 saved timeline fields through the right shelf");
        click(962, 94);
    }
    else if (phase == 25 && pixel(renderer, 938, 93) == 0x252b2e)
    {
        click(870, 189);
    }
    else if (phase == 26 && prompt)
    {
        submit_path("/Timed.swf", 1);
    }
    else if (phase == 27 && !prompt && access("Timed.swf", F_OK) == 0)
    {
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 timing phase %d\n", phase);
    ++phase;
}


/* EN: Observe the borrowed SDL renderer on its thread, then present once.
 * RU: Проверить кадр на потоке SDL и передать его на показ один раз. */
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

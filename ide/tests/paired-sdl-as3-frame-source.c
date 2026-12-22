/* Copyright (c) 2026 bhgv
 * EN: Drive AS2 frame actions in the installed AS3 scene editor.
 * RU: Управлять действиями кадров AS2 в установленном редакторе сцен AS3.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


/* EN: Wait for a rendered transition or an actual file before each action.
 * RU: Ждать смены кадра интерфейса или появления файла перед каждым действием. */
static void advance(SDL_Renderer *renderer)
{
    static int phase; /* EN/RU: Next UI transition / следующий переход интерфейса. */
    const int prompt = pixel(renderer, 660, 283) == 0x293d53;
    const int menu = pixel(renderer, 938, 285) == 0x252b2e;
    const int scene = pixel(renderer, 226, 144) == 0xe04444;
    if ((phase == 0 || phase == 3 || phase == 6) && scene && !menu && !prompt)
    {
        click(965, 285);
    }
    else if (phase == 1 && menu)
    {
        click(755, 349);
    }
    else if (phase == 2 && prompt)
    {
        submit_path("/Draft.as2", 1);
    }
    else if (phase == 4 && menu)
    {
        click(870, 349);
    }
    else if (phase == 5 && prompt)
    {
        submit_path("/Recovered.as2", 1);
    }
    else if (phase == 7 && menu && access("Recovered.as2", F_OK) == 0)
    {
        click(870, 317);
    }
    else if (phase == 8 && !scene && pixel(renderer, 301, 398) == 0x6ba3be && source_visible(renderer, 120, 395))
    {
        select_all();
        type_text("trace(\"FRAME_PROOF\");stop();");
        click(965, 125);
    }
    else if (phase == 9 && pixel(renderer, 938, 125) == 0x252b2e)
    {
        click(788, 125);
    }
    else if (phase == 10 && pixel(renderer, 310, 224) == 0xe04444)
    {
        /* EN: Focus the floating Output title before copying its transcript.
         * RU: Активировать плавающее окно Output перед копированием журнала. */
        for (int y = 425; y < 510; ++y)
        {
            if (pixel(renderer, 620, y) == 0x6ba3be && pixel(renderer, 640, y) == 0x6ba3be)
            {
                SDL_SetClipboardText("");
                click(620, y);
                chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
                ++phase;
                fputs("AS3 frame requested Output clipboard\n", stderr);
                return;
            }
        }
        return;
    }
    else if (phase == 11)
    {
        char *output = SDL_GetClipboardText();
        const int matched = output && strcmp(output, "FRAME_PROOF\n") == 0;
        SDL_free(output);
        if (!matched)
        {
            return;
        }
        puts("PASS AS3 Output copied the exact AS2 frame trace");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
    }
    else if (phase == 12 && pixel(renderer, 310, 224) != 0xe04444 && source_visible(renderer, 120, 395))
    {
        click(965, 93);
    }
    else if (phase == 13 && !prompt && pixel(renderer, 226, 144) == 0xe04444)
    {
        click(967, 20);
    }
    else if (phase == 14 && pixel(renderer, 765, 257) == 0x252b2e)
    {
        click(847, 84);
    }
    else if (phase == 15 && prompt)
    {
        submit_path("/Edited.svg", 1);
    }
    else if (phase == 16 && !prompt && access("Edited.svg", F_OK) == 0)
    {
        puts("PASS AS3 saved the edited frame through the right shelf");
        click(962, 94);
    }
    else if (phase == 17 && pixel(renderer, 938, 93) == 0x252b2e)
    {
        click(870, 157);
    }
    else if (phase == 18 && prompt)
    {
        submit_path("/Script.swf", 1);
    }
    else if (phase == 19 && !prompt && access("Script.swf", F_OK) == 0)
    {
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 frame phase %d\n", phase);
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

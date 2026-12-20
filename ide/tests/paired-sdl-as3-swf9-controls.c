/* Copyright (c) 2026 bhgv
 * EN: Export a SWF 9 with frame stops and buttons through the right shelf.
 * RU: Экспортировать SWF 9 с остановками и кнопками через правую полку.
 */
#define SDL_RenderPresent legacy_scene_replay
#include "paired-sdl-as3-svg.c"
#undef SDL_RenderPresent

static void controls(SDL_Renderer *renderer)
{
    switch (step)
    {
    case 0:
        if (!has_fill(renderer, 0xe04444))
        {
            return;
        }
        click(962, 94);
        break;
    case 1:
        if (pixel(renderer, 938, 93) != 0x252b2e)
        {
            return;
        }
        click(870, 189);
        step = 5; /* The shared destination replay starts at the prompt. */
        break;
    default:
        advance_scene_export(renderer);
        return;
    }
    ++step;
}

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
    controls(renderer);
    present_real(renderer);
}

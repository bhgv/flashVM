/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 arrow through separate fill, stroke and rectangle edits.
 * RU: Проверить стрелку AS3 на отдельных правках заливки, обводки и рамке.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>


/* EN: Post one selection drag within the displayed SVG sheet.
 * RU: Передать один жест выделения в пределах показанного листа SVG. */
static void drag(int x, int y, int end_x, int end_y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = end_x;
    event.motion.y = end_y;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = end_x;
    event.button.y = end_y;
    post(&event);
}


/* EN: Detect native blue stroke or selection coverage at the given pixel.
 * RU: Распознать синее покрытие штриха или выделения в пикселе. */
static int blue(SDL_Renderer *renderer, int x, int y)
{
    const unsigned color = pixel(renderer, x, y);
    return (color >> 16) + 32 < (color & 255) && (color & 255) > 140;
}


/* EN: Post the next gesture after the prior rendered response settles.
 * RU: Передать следующий жест после показа предыдущего результата. */
static Uint32 SDLCALL step(Uint32 delay, void *data)
{
    const int phase = (int)(intptr_t)data;
    (void)delay;
    switch (phase)
    {
    case 1:
        click(108, 42);
        break;
    case 2:
        drag(240, 138, 281, 183);
        break;
    case 3:
    case 6:
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 4:
        click(240, 98);
        break;
    case 5:
        drag(240, 98, 240, 82);
        break;
    case 7:
        drag(150, 114, 238, 157);
        break;
    case 8:
        drag(207, 135, 270, 210);
        break;
    case 9:
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        break;
    }
    return 0;
}


/* EN: Detect a written path, letting the real file owner finish the save.
 * RU: Распознать записанный путь после сохранения штатным владельцем. */
static int saved(void)
{
    char bytes[8192];
    FILE *source = fopen("Scene.svg", "r");
    size_t size;
    if (!source)
    {
        return 0;
    }
    size = fread(bytes, 1, sizeof(bytes)-1, source);
    fclose(source);
    bytes[size] = '\0';
    return strstr(bytes, "<path") != NULL && strstr(bytes, "stroke-width=\"8\"") != NULL;
}


/* EN: Observe rendered effects before proceeding to the next gesture.
 * RU: Проверить отрисованный результат перед переходом к следующему жесту. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    const unsigned fill = 0xe18437;
    const unsigned white = 0xffffff;
    int ready = 0;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    switch (phase)
    {
    case 0:
        ready = pixel(renderer, 240, 138) == fill && blue(renderer, 240, 98);
        break;
    case 1:
        ready = pixel(renderer, 102, 39) == 0xaed4f2;
        break;
    case 2:
        ready = blue(renderer, 240, 98) && pixel(renderer, 207, 114) == white &&
            pixel(renderer, 281, 184) == fill;
        break;
    case 3:
        ready = pixel(renderer, 207, 114) == fill && blue(renderer, 240, 98);
        break;
    case 4:
        ready = pixel(renderer, 240, 98) != 0x245ac4 && blue(renderer, 240, 98);
        break;
    case 5:
        ready = blue(renderer, 240, 82) && !blue(renderer, 240, 98) &&
            pixel(renderer, 207, 114) == fill;
        break;
    case 6:
        ready = !blue(renderer, 240, 82) && blue(renderer, 240, 98);
        break;
    case 7:
        ready = pixel(renderer, 237, 135) != fill || pixel(renderer, 238, 135) != fill;
        break;
    case 8:
        ready = pixel(renderer, 207, 135) == white && pixel(renderer, 270, 210) == fill;
        break;
    case 9:
        ready = saved();
        break;
    case 10:
        if (pixel(renderer, 870, 52) == 0x293d53)
        {
            phase++;
            click(630, 119);
        }
        break;
    }
    present(renderer);
    if (!ready)
    {
        return;
    }
    printf("AS3 selection phase %d\n", phase);
    fflush(stdout);
    if (++phase == 10)
    {
        close_native_window(renderer);
    }
    else if (!SDL_AddTimer(180, step, (void *)(intptr_t)phase))
    {
        exit(2);
    }
}

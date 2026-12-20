/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 Scene palette and the SVG view through native events.
 * RU: Управлять палитрой Scene и видом SVG в AS3 штатными событиями.
 */
#define _GNU_SOURCE /* SDL interposition / Перехват SDL. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>
#include <unistd.h>


/* EN: Release over another pane, away from the captured title or ruler.
 * RU: Отпустить над другим участком за пределами захваченной области. */
static void drag(int x, int y, int to_x, int to_y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = x;
    event.button.y = y;
    event.button.state = SDL_PRESSED;
    post(&event);
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = to_x;
    event.motion.y = to_y;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = to_x;
    event.button.y = to_y;
    post(&event);
}


/* EN: Keep Dis paused for tab changes, paper navigation and title drag.
 * RU: Держать Dis на паузе при смене вкладок, прокрутке листа и переносе панели. */
static Uint32 SDLCALL step(Uint32 delay, void *data)
{
    int phase = (int)(intptr_t)data;
    if (phase == 1 && access("dis-paused", F_OK))
    {
        return delay;
    }
    switch (phase)
    {
    case 1: click(621, 43); break;
    case 2: click(721, 43); break;
    case 3: click(821, 43); break;
    case 4: click(521, 43); break;
    case 5: click(407, 250); break;
    case 6: click(297, 250); break;
    case 7: drag(535, 22, 535, 202); break;
    case 8: click(112, 101); break;
    case 9: click(113, 76); break;
    case 10:
        click(227, 210);
        click(339, 210);
        click(167, 59);
        break;
    case 11: click(162, 40); break;
    case 12: click(505, 289); break;
    case 13: click(750, 267); break;
    case 14: click(750, 267); break;
    case 15: click(162, 40); break;
    case 16: click(162, 40); break;
    case 17: click(162, 40); break;
    case 18: click(112, 54); break;
    case 19: click(275, 152); break;
    case 20: click(825, 289); break;
    case 21: click(501, 265); break;
    case 22: click(359, 212); break;
    case 23: click(530, 259); break;
    case 24: click(162, 40); break;
    }
    return 0;
}


/* EN: Require each state to appear in the rendered frame before posting the next event.
 * RU: Дождаться каждого видимого изменения до следующего события. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *); /* Next renderer / Следующий обработчик. */
    static int phase; /* Last requested transition / Последний запрос. */
    const unsigned orange = 0xe18437, amber = 0xffcb71, selected = 0xaed4f2;
    const unsigned center = pixel(renderer, 240, 138);
    const unsigned layer = pixel(renderer, 482, 262);
    const unsigned second = pixel(renderer, 482, 282);
    int path = 0;
    for (int y = 207; y <= 212; ++y)
    {
        const unsigned color = pixel(renderer, 269, y);
        path |= (color >> 16) + 35 < (color & 255);
    }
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
        ready = center == orange && pixel(renderer, 555, 51) == amber && pixel(renderer, 297, 250) == 0x86a0a8 &&
            pixel(renderer, 102, 119) == selected && pixel(renderer, 161, 90) == 0xdbe3e4;
        break;
    case 1: ready = pixel(renderer, 650, 51) == amber; break;
    case 2: ready = pixel(renderer, 750, 51) == amber; break;
    case 3: ready = pixel(renderer, 850, 51) == amber; break;
    case 4: ready = pixel(renderer, 555, 51) == amber; break;
    case 5: ready = center == 0xffffff && pixel(renderer, 407, 250) == 0x86a0a8; break;
    case 6: ready = center == orange && pixel(renderer, 297, 250) == 0x86a0a8; break;
    case 7: ready = layer == 0x2557bd && pixel(renderer, 555, 231) == amber; break;
    case 8: ready = pixel(renderer, 102, 95) == selected; break;
    case 9: ready = pixel(renderer, 102, 73) == selected && pixel(renderer, 244, 65) == 0xe9edf2; break;
    case 10: ready = path; break;
    case 11: ready = !path; break;
    case 12: ready = second == 0x2557bd && center == orange; break;
    case 13: ready = layer == 0x2557bd && center != orange; break;
    case 14: ready = layer == 0x2557bd && center == orange; break;
    case 15: ready = layer == 0x2557bd && center != orange; break;
    case 16: ready = layer == 0x2557bd && center == orange; break;
    case 17: ready = layer == 0x2557bd && pixel(renderer, 555, 295) == 0x242b2f && center == orange; break;
    case 18: ready = pixel(renderer, 102, 48) == selected; break;
    case 19: ready = (pixel(renderer, 269, 114) & 255) > 160 &&
        (pixel(renderer, 269, 114) >> 16) < 190 && center == orange; break;
    case 20: ready = pixel(renderer, 555, 252) == 0x242b2f; break;
    case 21: ready = pixel(renderer, 880, 150) == 0x293d53; break;
    case 22: ready = pixel(renderer, 350, 207) != 0xffffff; break;
    case 23: ready = pixel(renderer, 217, 211) == 0x229955 && pixel(renderer, 359, 211) == 0xffffff; break;
    case 24: ready = pixel(renderer, 359, 211) == 0x229955 && pixel(renderer, 217, 211) == 0xffffff; break;
    case 25: ready = pixel(renderer, 870, 52) == 0x293d53; break;
    }
    present(renderer);
    if (!ready)
    {
        return;
    }
    if (phase == 0 || phase == 7)
    {
        FILE *gate = fopen(phase ? "table-shifted" : "table-ready", "w");
        if (!gate || fclose(gate))
        {
            exit(2);
        }
    }
    printf("AS3 scene phase %d\n", phase);
    fflush(stdout);
    if (++phase == 25)
    {
        close_native_window(renderer);
    }
    else if (phase == 26)
    {
        click(630, 119);
    }
    else if (!SDL_AddTimer(180, step, (void *)(intptr_t)phase))
    {
        exit(2);
    }
}

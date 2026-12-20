/* Copyright (c) 2026 bhgv
 * EN: Drive AS3 table translations and check the fixed rails and viewport outline.
 * RU: Сдвигать стол AS3 и проверять неподвижные полки и рамку области просмотра.
 */
#define _GNU_SOURCE /* SDL interposition / Перехват SDL. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>
#include <unistd.h>


/* EN: Scroll the exposed table by native detents, including a clamped reversal.
 * RU: Прокрутить фон стола штатными шагами, включая разворот на границе. */
static void scroll_table(int delta)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEWHEEL;
    event.wheel.y = delta;
    event.wheel.preciseY = (float)delta;
    event.wheel.mouseX = 880;
    event.wheel.mouseY = 530;
    post(&event);
}


/* EN: Wait between independent gestures for the quiet interval and a Dis receipt.
 * RU: Выждать паузу камеры и ответ Dis между отдельными жестами. */
static Uint32 SDLCALL gesture(Uint32 delay, void *data)
{
    (void)delay;
    switch ((intptr_t)data)
    {
    case 1:
        if (access("dis-paused", F_OK))
        {
            return 10;
        }
        scroll_table(1);
        scroll_table(1);
        scroll_table(-1);
        scroll_table(-1);
        break;
    case 2:
        scroll_table(1);
        break;
    case 3:
        click(970, 586);
        break;
    case 4:
        click(970, 405);
        break;
    case 5:
    {
        SDL_Event event = {0};
        event.type = SDL_MOUSEBUTTONDOWN;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.state = SDL_PRESSED;
        event.button.x = 880;
        event.button.y = 540;
        post(&event);
        event.type = SDL_MOUSEBUTTONUP;
        event.button.state = SDL_RELEASED;
        event.button.y = 500;
        post(&event);
        break;
    }
    }
    return 0;
}


/* EN: Recognize the antialiased yellow outline over a pane tile or the map background.
 * RU: Найти сглаженную жёлтую рамку поверх плитки окна или фона карты. */
static int outline(SDL_Renderer *renderer, int y)
{
    unsigned rgb = pixel(renderer, 978, y);
    return (rgb >> 16) > 180 && ((rgb >> 8) & 255) > 160 && (rgb & 255) < 150;
}


/* EN: Advance only after both the scene and the minimap reach the requested position.
 * RU: Продолжить только после перемещения и сцены, и рамки в ожидаемые позиции. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *); /* Next renderer / Следующий обработчик. */
    static int phase; /* Last posted gesture / Последний отправленный жест. */
    static unsigned card, rail; /* Fixed shelf samples / Точки неподвижных полок. */
    const unsigned orange = 0xe18437;
    const unsigned center = pixel(renderer, 240, 138);
    const unsigned above = pixel(renderer, 240, 74);
    const unsigned card_now = pixel(renderer, 32, 44);
    const unsigned rail_now = pixel(renderer, 967, 30);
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
    if (phase == 0 && center == orange && card_now == orange && outline(renderer, 401))
    {
        card = card_now;
        rail = rail_now;
        ready = 1;
    }
    else if (phase > 0 && phase < 6 && card == card_now && rail == rail_now)
    {
        ready = (phase == 1 && above == orange && center != orange && outline(renderer, 404)) ||
            (phase == 2 && center == orange && above == orange && outline(renderer, 402)) ||
            (phase == 3 && center != orange && above != orange && outline(renderer, 562)) ||
            (phase == 4 && center == orange && above != orange && outline(renderer, 401)) ||
            (phase == 5 && center == orange && above == orange && outline(renderer, 402));
    }
    present(renderer);
    if (ready)
    {
        if (phase == 0 || phase == 2)
        {
            FILE *gate = fopen(phase ? "table-shifted" : "table-ready", "w");
            if (!gate || fclose(gate))
            {
                exit(2);
            }
        }
        printf("AS3 table phase %d\n", phase);
        fflush(stdout);
        if (++phase == 6)
        {
            close_native_window(renderer);
        }
        else if (!SDL_AddTimer(450, gesture, (void *)(intptr_t)phase))
        {
            exit(2);
        }
    }
}

/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 Open dialog through real SDL input and rendered state.
 * RU: Проверить AS3-диалог Open через ввод SDL и отрисованное состояние.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include <SDL.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int step; /* Number of admitted replay transitions. */


/* EN: Send one borrowed input event to the native widget owner.
 * RU: Передать заимствованное событие штатному владельцу виджетов. */
static void post(SDL_Event *event)
{
    if (SDL_PushEvent(event) != 1)
    {
        fprintf(stderr, "AS3 desktop input: %s\n", SDL_GetError());
        exit(2);
    }
}


/* EN: Click one point in native window pixels.
 * RU: Щёлкнуть в точке нативного окна в пикселях. */
static void click(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = x;
    event.button.y = y;
    event.button.state = SDL_PRESSED;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.state = SDL_RELEASED;
    post(&event);
}


/* EN: Sample one device pixel before the renderer presents the frame.
 * RU: Прочитать один пиксель устройства до показа кадра. */
static unsigned int pixel(SDL_Renderer *renderer, int x, int y)
{
    const SDL_Rect sample = {x, y, 1, 1};
    unsigned char rgb[3];
    if (SDL_RenderReadPixels(renderer, &sample, SDL_PIXELFORMAT_RGB24, rgb, 3) != 0)
    {
        return 0;
    }
    return ((unsigned int)rgb[0] << 16) | ((unsigned int)rgb[1] << 8) | rgb[2];
}


/* EN: Find a visible document title band, distinct from the shell and dialog.
 * RU: Найти полосу заголовка окна, отличную от оболочки и диалога. */
static int document_visible(SDL_Renderer *renderer)
{
    for (int y = 52; y < 332; y += 12)
    {
        if (pixel(renderer, 180, y) == 0x4b657d || pixel(renderer, 410, y) == 0x4b657d)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Advance the replay only after the previous visible result exists.
 * RU: Продвинуть сценарий только после появления предыдущего видимого результата. */
static void advance(SDL_Renderer *renderer)
{
    const unsigned int menu = pixel(renderer, 225, 58);
    const unsigned int modal = pixel(renderer, 660, 283);
    switch (step)
    {
    case 0:
        if (pixel(renderer, 13, 61) != 0x30445b) { return; }
        click(25, 61);
        break;
    case 1:
    case 4:
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b) { return; }
        click(110, 63);
        break;
    case 2:
        if (modal != 0x293d53) { return; }
        click(355, 266);
        break;
    case 3:
        if (modal == 0x293d53) { return; }
        puts("PASS AS3 Open cancellation cleared the Limbo dialog");
        click(25, 61);
        break;
    case 5:
        if (modal != 0x293d53) { return; }
        click(310, 194);
        {
            SDL_Event event = {0};
            event.type = SDL_TEXTINPUT;
            strcpy(event.text.text, "/probe-\xd0\xaf.as3");
            post(&event);
        }
        click(285, 266);
        break;
    case 6:
        if (modal == 0x293d53 || !document_visible(renderer)) { return; }
        puts("PASS AS3 Open displayed the requested workspace document");
        click(25, 61);
        break;
    case 7:
        if (menu != 0x293d53) { return; }
        click(110, 91);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN: Observe UI state before calling the real SDL presentation.
 * RU: Проверить состояние интерфейса перед штатным показом SDL. */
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

/* Copyright (c) 2026 bhgv
 * EN: Drive a bound script, Movie Watch tabs and the running guest's controls through SDL.
 * RU: Проверить связанный скрипт, вкладки Movie Watch и управление выполняемым гостем через SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Find an exact color in the specified client rectangle, returning its first pixel.
 * RU: Найти точный цвет в прямоугольнике окна и вернуть координаты первого пикселя. */
static int find_color(SDL_Renderer *renderer, SDL_Rect rectangle, unsigned int color, SDL_Point *hit)
{
    unsigned char pixels[176 * 181 * 3];
    size_t size = (size_t)rectangle.w * rectangle.h * 3;
    if (size > sizeof(pixels) ||
        SDL_RenderReadPixels(renderer, &rectangle, SDL_PIXELFORMAT_RGB24, pixels, rectangle.w * 3))
    {
        return 0;
    }
    for (size_t i = 0; i < size; i += 3)
    {
        unsigned int sample = ((unsigned int)pixels[i] << 16) | ((unsigned int)pixels[i + 1] << 8) | pixels[i + 2];
        if (sample == color || (color == 0x1687df &&
            pixels[i + 2] > pixels[i] + 35 && pixels[i + 1] > pixels[i] + 15))
        {
            if (hit)
            {
                hit->x = rectangle.x + (int)(i / 3 % rectangle.w);
                hit->y = rectangle.y + (int)(i / 3 / rectangle.w);
            }
            return 1;
        }
    }
    return 0;
}


/* EN: Check both fragments in the clipboard from the current inspector view.
 * RU: Сверить два фрагмента буфера обмена из текущего вида инспектора. */
static int copied(const char *first, const char *second)
{
    char *text = SDL_GetClipboardText();
    int matches = text && strstr(text, first) && strstr(text, second);
    SDL_free(text);
    return matches;
}


/* EN: Clear any stale response and copy the active inspector view.
 * RU: Очистить устаревший ответ и скопировать активный вид инспектора. */
static void copy_watch(void)
{
    SDL_SetClipboardText("");
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Move the scalar card, keeping the button down until the preview follows.
 * RU: Переместить карточку, удерживая кнопку до появления предпросмотра. */
static void move_scalar_card(void)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = 520;
    event.button.y = 236;
    post(&event);
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = 584;
    event.motion.y = 281;
    post(&event);
}


/* EN: Release the button at the final position after checking the held frame.
 * RU: Отпустить кнопку в конечной точке после проверки кадра во время движения. */
static void release_scalar_card(void)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = 584;
    event.button.y = 281;
    post(&event);
}


/* EN: Replay only after the previous visible change or copied response has arrived.
 * RU: Продолжить сценарий после видимого изменения либо ответа буфера обмена. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase = -1, reported;
    const SDL_Rect contour = {207, 123, 48, 46};
    const SDL_Rect bound_gutter = {264, 410, 22, 43};
    const SDL_Rect source_menu = {282, 412, 178, 160};
    SDL_Point menu;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (phase == -1 && pixel(renderer, 226, 144) == 0xe04444)
    {
        ++phase;
        click(112, 54);
    }
    else if (phase == 0 && pixel(renderer, 102, 48) == 0xaed4f2)
    {
        ++phase;
        click(226, 144);
    }
    else if (phase == 1 && find_color(renderer, contour, 0x1687df, NULL))
    {
        ++phase;
        context_click(226, 144);
    }
    else if (phase == 2 && pixel(renderer, 228, 145) == 0x293d53)
    {
        ++phase;
        click(247, 190);
    }
    else if (phase == 3 && pixel(renderer, 300, 392) == 0x6ba3be &&
             pixel(renderer, 288, 418) == 0 && pixel(renderer, 289, 418) == 0xf2f3f1)
    {
        phase = 30;
        type_text("this._rot");
    }
    else if (phase == 30 && find_color(renderer, (SDL_Rect){291, 431, 170, 100}, 0x293d53, NULL))
    {
        phase = 31;
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        select_all();
        copy_watch();
    }
    else if (phase == 31 && copied("this._rotation", "this._rotation"))
    {
        phase = 4;
        puts("PASS bound AS2 completion opened and inserted the MovieClip property");
        type_text("this._rotation += 2;");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("this.gotoAndPlay(1);");
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 4 && movie_stop_stamp(renderer))
    {
        ++phase;
        click(136, 397);
    }
    else if (phase == 5 && find_color(renderer, bound_gutter, 0x785210, NULL))
    {
        ++phase;
        puts("PASS bound editor shows the next execution line");
        context_click(338, 419);
    }
    else if (phase == 6 && find_color(renderer, source_menu, 0x293d53, &menu))
    {
        ++phase;
        click(menu.x + 55, menu.y + 144);
        copy_watch();
    }
    else if (phase == 7 && copied("Clip_1 AS2.as2 · this._rotation]", "\n= 0"))
    {
        phase = 32;
        puts("PASS bound source context added the selected property to Movie Watch");
        click(909, 166);
        click(925, 34);
        copy_watch();
    }
    else if (phase == 32 && copied("<polyline", "Pin / unpin") && copied("<svg", "Run until the next stop"))
    {
        phase = 33;
        puts("PASS debugger help illustrated the visible controls and open submenu as SVG");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        click(909, 166);
        click(575, 211);
    }
    else if (phase == 33 && pixel(renderer, 483, 237) == 0x19354c &&
             find_color(renderer, (SDL_Rect){482, 375, 65, 110}, 0x30445b, NULL))
    {
        phase = 34;
        puts("PASS Movie Watch fitted the graph above the breakpoint footer");
        click(826, 211);
    }
    else if (phase == 34 && pixel(renderer, 635, 321) == 0xf0f4f8 &&
             pixel(renderer, 550, 348) == 0x192f43)
    {
        phase = 35;
        puts("PASS Movie Watch fitted a scalar card to its single value");
        move_scalar_card();
    }
    else if (phase == 35 && pixel(renderer, 704, 370) == 0xf0f4f8 &&
             pixel(renderer, 550, 259) == 0x192f43)
    {
        phase = 36;
        puts("PASS Movie Watch moved the AS2 scalar card while the pointer was held");
        release_scalar_card();
    }
    else if (phase == 36 && pixel(renderer, 704, 370) == 0xf0f4f8)
    {
        phase = 8;
        click(744, 211);
        copy_watch();
    }
    else if (phase == 8 && copied("Backdrop", "Guide"))
    {
        ++phase;
        puts("PASS Movie Watch shows the compiled scene's authored layers");
        click(136, 397);
        click(337, 435);
        chord(SDLK_F2, SDL_SCANCODE_F2, KMOD_NONE);
    }
    else if (phase == 9 && find_color(renderer, bound_gutter, 0xc92e42, NULL))
    {
        ++phase;
        puts("PASS F2 set a guest-confirmed breakpoint on the call line in the bound editor");
        chord(SDLK_F2, SDL_SCANCODE_F2, KMOD_NONE);
    }
    else if (phase == 10 && !find_color(renderer, bound_gutter, 0xc92e42, NULL))
    {
        ++phase;
        click(878, 70);
    }
    else if (phase == 11 && pixel(renderer, 193, 73) == 0x335144 &&
             pixel(renderer, 857, 81) == 0x607a8d && pixel(renderer, 841, 460) == 0x243b52)
    {
        ++phase;
        puts("PASS Movie Watch and Pause stay visible while the guest runs");
        click(879, 87);
    }
    else if (phase == 12 && movie_stop_stamp(renderer))
    {
        ++phase;
        puts("PASS paused the guest from the retained debugger controls");
        fflush(stdout);
        click(775, 82);
    }
    else if (phase == 13 && pixel(renderer, 193, 73) != 0x395769 &&
             pixel(renderer, 193, 73) != 0x335144)
    {
        ++phase;
        close_native_window(renderer);
    }
    else if (phase == 14 && pixel(renderer, 870, 52) == 0x293d53)
    {
        ++phase;
        click(630, 119);
    }
    if (phase != reported)
    {
        reported = phase;
        fprintf(stderr, "AS3 bound debug session phase %d\n", phase);
    }
    present(renderer);
}

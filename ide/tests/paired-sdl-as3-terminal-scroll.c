/* Copyright (c) 2026 bhgv
 * EN: Observe a live AS3 terminal while a Limbo program appends rows.
 * RU: Проверить живой терминал AS3, пока программа Limbo добавляет строки.
 */
#define _GNU_SOURCE /* SDL interposition / Перехват SDL. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Move the terminal into the visible desktop by its title.
 * RU: Перенести терминал за заголовок в видимую часть рабочего стола. */
static void move_terminal(void)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = 225;
    event.button.y = 396;
    post(&event);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = 225;
    event.motion.y = 245;
    post(&event);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = 225;
    event.button.y = 245;
    post(&event);
}


/* EN: Send vertical detents over the transcript, above the command entry.
 * RU: Прокрутить журнал по вертикали над строкой ввода. */
static void wheel(int y, int delta)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEWHEEL;
    event.wheel.y = delta;
    event.wheel.preciseY = (float)delta;
    event.wheel.mouseX = 180;
    event.wheel.mouseY = y;
    post(&event);
}


/* EN: Let the move receipt reach the terminal before starting to read and type.
 * RU: Дождаться подтверждения перемещения перед чтением и вводом. */
static Uint32 SDLCALL read_scrollback(Uint32 delay, void *input)
{
    (void)delay;
    wheel(*(const int *)input - 90, 5);
    return 0;
}


/* EN: Read the entry's top edge in the moved terminal.
 * RU: Найти верхний край поля ввода в перемещённом терминале. */
static int entry(SDL_Renderer *renderer)
{
    const SDL_Rect region = {160, 300, 1, 298};
    unsigned char pixels[298 * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 3) != 0)
    {
        return 0;
    }
    for (int i = 0; i < region.h; ++i)
    {
        const unsigned char *color = pixels + i * 3;
        if (color[0] == 0x21 && color[1] == 0x33 && color[2] == 0x45)
        {
            return region.y + i;
        }
    }
    return 0;
}


/* EN: Count thumb pixels on the vertical track above the entry.
 * RU: Посчитать пиксели бегунка на вертикальной полосе над вводом. */
static int thumb_height(SDL_Renderer *renderer, int input)
{
    const SDL_Rect region = {451, input - 197, 1, 194};
    unsigned char pixels[194 * 3];
    int count = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 3) != 0)
    {
        return 0;
    }
    for (int i = 0; i < region.h; ++i)
    {
        const unsigned char *color = pixels + i * 3;
        if (color[0] == 0x86 && color[1] == 0xa0 && color[2] == 0xa8)
        {
            ++count;
        }
    }
    return count;
}


/* EN: Compare the visible glyphs at a fixed offset from the command entry.
 * RU: Сравнить видимые глифы на фиксированном расстоянии от строки ввода. */
static unsigned body(SDL_Renderer *renderer, int input)
{
    const SDL_Rect region = {108, input - 195, 110, 150};
    unsigned char pixels[110 * 150 * 3];
    unsigned hash = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 110 * 3) != 0)
    {
        exit(2);
    }
    for (size_t i = 0; i < sizeof(pixels); ++i)
    {
        hash = hash * 31 + pixels[i];
    }
    return hash;
}


/* EN: Confirm the line reached the native input field before submitting it.
 * RU: Убедиться, что строка появилась в нативном поле, прежде чем отправить её. */
static int entry_text(SDL_Renderer *renderer, int input)
{
    const SDL_Rect region = {106, input + 2, 130, 16};
    unsigned char pixels[130 * 16 * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 130 * 3) != 0)
    {
        return 0;
    }
    int coverage = 0;
    for (size_t i = 0; i < sizeof(pixels); i += 3)
    {
        if (pixels[i] > 170 && pixels[i + 1] > 178 && pixels[i + 2] > 185)
        {
            ++coverage;
        }
    }
    return coverage > region.h;
}


/* EN: Open the visual build menu after the initial source scan can complete.
 * RU: Открыть видимое меню сборки после начального разбора исходника. */
static Uint32 SDLCALL open_build(Uint32 delay, void *unused)
{
    (void)delay;
    (void)unused;
    click(961, 126);
    return 0;
}


/* EN: Admit each next action from the rendered terminal, not the event queue.
 * RU: Выполнять следующий шаг по отрисованному терминалу. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static int before_height;
    static int placed_input;
    static unsigned old_end, reading, new_end;
    const unsigned thumb = 0x86a0a8;
    const int input = entry(renderer);
    int height = 0;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    if (input > 350)
    {
        height = thumb_height(renderer, input);
    }
    switch (phase)
    {
    case 0:
        if (source_visible(renderer, 120, 23))
        {
            ++phase;
            if (!SDL_AddTimer(1800, open_build, NULL))
            {
                exit(2);
            }
        }
        break;
    case 1:
        if (pixel(renderer, 920, 194) == 0x30445b)
        {
            ++phase;
            click(732, 194);
        }
        break;
    case 2:
        if (pixel(renderer, 451, 571) == thumb && pixel(renderer, 420, 396) == 0x6ba3be)
        {
            ++phase;
            move_terminal();
        }
        break;
    case 3:
        if (height > 0 && pixel(renderer, 451, input - 4) == thumb)
        {
            ++phase;
            before_height = height;
            old_end = body(renderer, input);
            placed_input = input;
            if (!SDL_AddTimer(450, read_scrollback, &placed_input))
            {
                exit(2);
            }
        }
        break;
    case 4:
        if (height == before_height && pixel(renderer, 451, input - 4) != thumb && body(renderer, input) != old_end)
        {
            ++phase;
            reading = body(renderer, input);
            click(160, input + 7);
            type_text("first update");
        }
        break;
    case 5:
        if (height == before_height && entry_text(renderer, input))
        {
            ++phase;
            chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        }
        break;
    case 6:
        if (height > 0 && height < before_height && body(renderer, input) == reading)
        {
            ++phase;
            before_height = height;
            click(451, input - 4);
        }
        break;
    case 7:
        if (height == before_height && pixel(renderer, 451, input - 4) == thumb && body(renderer, input) != reading)
        {
            ++phase;
            new_end = body(renderer, input);
            click(160, input + 7);
            type_text("second update");
        }
        break;
    case 8:
        if (height == before_height && entry_text(renderer, input))
        {
            ++phase;
            chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        }
        break;
    case 9:
        if (height > 0 && height < before_height && pixel(renderer, 451, input - 4) == thumb && body(renderer, input) != new_end)
        {
            ++phase;
            puts("PASS AS3 terminal kept scrollback and followed new output only from the end");
            fflush(stdout);
            close_native_window(renderer);
        }
        break;
    }
    present(renderer);
}

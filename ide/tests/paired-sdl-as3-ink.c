/* Copyright (c) 2026 bhgv
 * EN: Measure visible brush samples and verify release while Dis is stopped.
 * RU: Измерять показ кисти и проверять отпускание при остановленной Dis.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>

enum { Samples = 19 };
enum { StartX = 184, StartY = 206, TranslatedX = 200, TranslatedY = 196 };
enum { AnchorX = 194, AnchorY = 195, NodeX = 183, NodeY = 176 };
static Uint32 posted; /* EN/RU: Last SDL sample time / время последнего события. */


/* EN: Move one local path or handle through the same captured SDL pointer used by the IDE.
 * RU: Переместить контур или ручку штатным захваченным указателем SDL. */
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


/* EN: Place each input on a fresh part of the sheet, including several sharp bends.
 * RU: Поместить каждый отсчёт на чистую часть листа, включая резкие повороты. */
static void brush_event(int sample)
{
    SDL_Event event = {0};
    const int x = 184 + 12 * sample;
    const int y = 206 + 7 * (sample % 5);
    posted = SDL_GetTicks();
    if (sample == 0 || sample == Samples)
    {
        event.type = sample ? SDL_MOUSEBUTTONUP : SDL_MOUSEBUTTONDOWN;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.state = sample ? SDL_RELEASED : SDL_PRESSED;
        event.button.x = x;
        event.button.y = y;
    }
    else
    {
        event.type = SDL_MOUSEMOTION;
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x;
        event.motion.y = y;
    }
    post(&event);
    if (!sample)
    {
        event.type = SDL_MOUSEMOTION;
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x + 3;
        event.motion.y = y;
        post(&event);
    }
}


/* EN: Request explicit Save after resuming Dis. Close only after verifying the file.
 * RU: Запросить сохранение после продолжения Dis. Закрыть только после проверки файла. */
static Uint32 SDLCALL save_and_close(Uint32 delay, void *data)
{
    char text[8192];
    FILE *source = NULL;
    size_t size;
    if (access("dis-resumed", F_OK))
    {
        return delay;
    }
    source = fopen("Scene.svg", "r");
    if (!source)
    {
        return delay;
    }
    size = fread(text, 1, sizeof(text)-1, source);
    fclose(source);
    text[size] = '\0';
    if (!strstr(text, "fill=\"#245ac4\" stroke=\"none\""))
    {
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        return delay;
    }
    puts("PASS AS3 saved the brush as a filled SVG path");
    fflush(stdout);
    SDL_Event event = {0};
    event.type = SDL_WINDOWEVENT;
    event.window.event = SDL_WINDOWEVENT_CLOSE;
    event.window.windowID = *(const Uint32 *)data;
    post(&event);
    return 0;
}


/* EN: Wait outside the display owner for the runner's Dis pause or resume.
 * RU: Дождаться паузы или продолжения Dis вне потока показа. */
static Uint32 SDLCALL gate(Uint32 delay, void *data)
{
    if (data)
    {
        if (access("dis-paused", F_OK))
        {
            return delay;
        }
        brush_event(0);
    }
    return 0;
}


/* EN: Identify colored brush coverage, including antialiasing at narrow widths.
 * RU: Узнать покрытие синей кисти, включая сглаживание тонкого штриха. */
static int blue_at(SDL_Renderer *renderer, int x, int y, int radius)
{
    for (int dy = -radius; dy <= radius; dy++)
    {
        for (int dx = -radius; dx <= radius; dx++)
        {
            const unsigned color = pixel(renderer, x+dx, y+dy);
            if ((color >> 16) + 32 < (color & 255) && (color & 255) > 140)
            {
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Recognize the antialiased coverage of a stroke at its expected sample position.
 * RU: Найти покрытие сглаженного штриха вокруг ожидаемого отсчёта. */
static int blue(SDL_Renderer *renderer, int sample)
{
    return blue_at(renderer, StartX + 12 * sample, StartY + 7 * (sample % 5), 1);
}


/* EN: Match the selected brush at its preserved press point, independent of interior smoothing.
 * RU: Найти выделение мазка у сохранённой точки нажатия независимо от сглаживания середины. */
static int selected_brush(SDL_Renderer *renderer)
{
    const SDL_Rect region = {204, 200, 32, 8};
    unsigned char pixels[32 * 8 * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, region.w * 3))
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(pixels); i += 3)
    {
        if (pixels[i] < 235 && pixels[i + 1] > pixels[i] + 10 && pixels[i + 2] > pixels[i + 1] + 5)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Read pixels from the displayed sheet before scheduling the following input.
 * RU: Прочитать пиксели показанного листа до отправки следующего события. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase = -1;
    static Uint32 window_id;
    int sample = phase;
    int visible;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    if (phase < 0 && pixel(renderer, 240, 138) == 0xe18437 &&
        pixel(renderer, 184, 206) == 0xffffff)
    {
        FILE *marker = fopen("table-ready", "w");
        if (!marker || fclose(marker) || !SDL_AddTimer(10, gate, renderer))
        {
            exit(2);
        }
        phase = 0;
    }
    else if (sample >= 0 && sample < Samples)
    {
        visible = blue(renderer, sample);
        if (visible)
        {
            printf("AS3 brush sample %d %u ms\n", sample, (unsigned)(SDL_GetTicks() - posted));
            fflush(stdout);
            brush_event(++phase);
        }
    }
    else if (phase == Samples)
    {
        if (!blue(renderer, Samples / 2))
        {
            fputs("AS3 brush disappeared on release while Dis was stopped\n", stderr);
            exit(2);
        }
        click(112, 54);
        click(184, 206);
        phase++;
    }
    else if (phase == Samples + 1 && blue(renderer, 0) &&
             pixel(renderer, 102, 48) == 0xaed4f2 && selected_brush(renderer))
    {
        puts("PASS AS3 switched from Brush to Selection with the stroke still visible");
        puts("PASS AS3 kept the first pointer tap while switching to the selection tool");
        fflush(stdout);
        phase++;
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    }
    else if (phase == Samples + 2 && !blue(renderer, 0))
    {
        puts("PASS AS3 brush remained visible on release and Undo cleared it");
        fflush(stdout);
        phase++;
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
    }
    else if (phase == Samples + 3 && blue(renderer, 0))
    {
        puts("PASS AS3 restored the local stroke with Redo while Dis was stopped");
        fflush(stdout);
        phase++;
        drag(StartX, StartY, TranslatedX, TranslatedY);
    }
    else if (phase == Samples + 4 && !blue(renderer, 0) && blue_at(renderer, TranslatedX, TranslatedY, 2))
    {
        phase++;
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    }
    else if (phase == Samples + 5 && blue(renderer, 0) && !blue_at(renderer, TranslatedX, TranslatedY, 2))
    {
        phase++;
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
    }
    else if (phase == Samples + 6 && !blue(renderer, 0) && blue_at(renderer, TranslatedX, TranslatedY, 2))
    {
        puts("PASS AS3 translated, undid and redid the local brush stroke");
        fflush(stdout);
        phase++;
        click(135, 54);
    }
    else if (phase == Samples + 7 && pixel(renderer, 126, 48) == 0xaed4f2)
    {
        phase++;
        drag(AnchorX, AnchorY, NodeX, NodeY);
    }
    else if (phase == Samples + 8 && blue_at(renderer, NodeX, NodeY, 5))
    {
        phase++;
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    }
    else if (phase == Samples + 9 && !blue_at(renderer, NodeX, NodeY, 5))
    {
        phase++;
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
    }
    else if (phase == Samples + 10 && blue_at(renderer, NodeX, NodeY, 5))
    {
        puts("PASS AS3 moved a local brush node and replayed the edit");
        fflush(stdout);
        phase++;
        FILE *marker = fopen("table-shifted", "w");
        if (!marker || fclose(marker))
        {
            exit(2);
        }
        window_id = SDL_GetWindowID(SDL_RenderGetWindow(renderer));
        if (!SDL_AddTimer(250, save_and_close, &window_id))
        {
            exit(2);
        }
    }
    present(renderer);
}

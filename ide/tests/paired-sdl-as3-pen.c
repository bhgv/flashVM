/* Copyright (c) 2026 bhgv
 * EN: Check editable cubic Pen input and measure its visible handle with Dis stopped.
 * RU: Проверить кубические кривые пера и замерить показ ручки при остановленной Dis.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>
#include <unistd.h>

enum { Anchors = 96, Samples = 12 };
static Uint32 posted; /* EN/RU: Last submitted motion time / время последнего движения. */

/* EN/RU: Count persisted blue paths / посчитать сохранённые синие контуры. */
static int saved(void);

/* EN: Create a runner gate after the corresponding visible result.
 * RU: Открыть ворота сценария после появления соответствующего результата. */
static void gate(const char *name)
{
    FILE *marker = fopen(name, "w");
    if (!marker || fclose(marker))
    {
        exit(2);
    }
}


/* EN: Press or release one anchor in device coordinates.
 * RU: Нажать или отпустить одну опору в координатах устройства. */
static void anchor(int x, int y, int pressed)
{
    SDL_Event event = {0};
    event.type = pressed ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = pressed ? SDL_PRESSED : SDL_RELEASED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
}


/* EN: Move the active handle away from its previous endpoint.
 * RU: Сместить активную ручку от её предыдущего конца. */
static void motion(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = x;
    event.motion.y = y;
    post(&event);
}


/* EN: Enter many cubic anchors below the sample art when the runner has paused Dis.
 * RU: Ввести ряд опор кубических кривых под рисунком после остановки Dis. */
static Uint32 SDLCALL draw_prefix(Uint32 delay, void *data)
{
    (void)data;
    if (access("dis-paused", F_OK))
    {
        return delay;
    }
    for (int i = 0; i < Anchors; ++i)
    {
        const int row = i / 12;
        const int column = row % 2 ? 11 - i % 12 : i % 12;
        const int x = i == 0 ? 350 : 181 + 13 * column;
        const int y = i == 0 ? 214 : 201 + 5 * row;
        anchor(x, y, 1);
        anchor(x + 2, y - 3, 0);
    }
    anchor(375, 111, 1);
    return 0;
}


/* EN: Vary handle length and direction above the stored path.
 * RU: Менять длину и направление ручки выше сохранённого черновика. */
static int sample_y(int sample)
{
    return sample % 2 ? 100 - sample : 126 + sample;
}


/* EN: Require visible blue coverage near the current endpoint.
 * RU: Потребовать синее покрытие рядом с текущим концом ручки. */
static int blue(SDL_Renderer *renderer, int x, int y)
{
    for (int dy = -2; dy <= 2; ++dy)
    {
        for (int dx = -2; dx <= 2; ++dx)
        {
            unsigned rgb = pixel(renderer, x + dx, y + dy);
            if ((rgb >> 16) + 35 < (rgb & 255))
            {
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Queue a visible completion and save after the service has resumed.
 * RU: Завершить видимой кнопкой и сохранить после возобновления службы. */
static Uint32 SDLCALL finish_path(Uint32 delay, void *data)
{
    if (!data && access("dis-resumed", F_OK))
    {
        return delay;
    }
    if (data)
    {
        if (saved() >= (int)(intptr_t)data)
        {
            return 0;
        }
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        return delay;
    }
    else
    {
        click(177, 58);
        if (!SDL_AddTimer(1000, finish_path, (void *)1))
        {
            exit(2);
        }
    }
    return 0;
}


/* EN: Count saved Pen strokes. Python checks the full XML and the path verbs.
 * RU: Посчитать штрихи пера. Python проверит весь XML и команды контуров. */
static int saved(void)
{
    char text[8192];
    FILE *file = fopen("Scene.svg", "r");
    const char *path = text;
    int total = 0;
    if (!file)
    {
        return 0;
    }
    size_t count = fread(text, 1, sizeof(text) - 1, file);
    fclose(file);
    text[count] = '\0';
    while ((path = strstr(path, "stroke=\"#245ac4\"")) != NULL)
    {
        total++;
        path++;
    }
    return total;
}


/* EN: Reuse the active Pen, closing a new path by pressing its first anchor.
 * RU: Тем же пером замкнуть новый путь нажатием на его первую опору. */
static Uint32 SDLCALL close_path(Uint32 delay, void *data)
{
    (void)delay;
    (void)data;
    click(356, 149);
    click(397, 151);
    click(378, 185);
    click(356, 149);
    if (!SDL_AddTimer(1000, finish_path, (void *)2))
    {
        exit(2);
    }
    return 0;
}


/* EN: Drive each drag step from its visible response. Retire the paired window normally.
 * RU: Отправлять движение после показа предыдущего. Завершить парное окно штатно. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static int sample;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    if (phase == 0 && pixel(renderer, 240, 138) == 0xe18437)
    {
        phase = 1;
        click(113, 76);
    }
    else if (phase == 1 && pixel(renderer, 102, 73) == 0xaed4f2)
    {
        phase = 2;
        gate("table-ready");
        if (!SDL_AddTimer(20, draw_prefix, NULL))
        {
            exit(2);
        }
    }
    else if (phase == 2 && blue(renderer, 375, 111) && blue(renderer, 194, 201))
    {
        phase = 3;
        posted = SDL_GetTicks();
        motion(407, sample_y(sample));
    }
    else if (phase == 3 && blue(renderer, 407, sample_y(sample)) &&
        (sample == 0 || !blue(renderer, 407, sample_y(sample - 1))))
    {
        printf("AS3 Pen sample %d %u ms\n", sample, (unsigned)(SDL_GetTicks() - posted));
        fflush(stdout);
        if (++sample < Samples)
        {
            posted = SDL_GetTicks();
            motion(407, sample_y(sample));
        }
        else
        {
            phase = 4;
            anchor(407, sample_y(sample - 1), 0);
            gate("table-shifted");
            if (!SDL_AddTimer(35, finish_path, NULL))
            {
                exit(2);
            }
        }
    }
    else if (phase == 4 && saved())
    {
        phase = 5;
        if (!SDL_AddTimer(750, close_path, NULL))
        {
            exit(2);
        }
    }
    else if (phase == 5 && saved() == 2)
    {
        phase = 6;
        close_native_window(renderer);
    }
    else if (phase == 6 && pixel(renderer, 870, 52) == 0x293d53)
    {
        phase = 7;
        click(630, 119);
    }
    present(renderer);
}

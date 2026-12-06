/* Copyright (c) 2026 bhgv
 * EN: Replay real SDL events at points copied from the displayed IDE.
 * RU: Воспроизводить события SDL в точках, скопированных из показанной IDE.
 */
#define _GNU_SOURCE
#include "SDL.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int sequence;     /* Last consumed numbered input file. */
static int action;       /* Drag left (1), double click (2), click (3), drag middle (4). */
static int start_x;      /* Window-device input coordinate. */
static int start_y;      /* Window-device input coordinate. */
static int end_x;        /* Final drag coordinate. */
static int end_y;        /* Final drag coordinate. */
static int sample;       /* Index within the scripted gesture. */
static SDL_atomic_t busy;    /* One active timer owns the copied input. */


/* EN: Post one admitted pointer event. RU: Передать одно событие указателя. */
static void event_at(Uint32 type, unsigned button, int x, int y)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = type;
    if (type == SDL_MOUSEMOTION)
    {
        event.motion.state = SDL_BUTTON(button);
        event.motion.x = x;
        event.motion.y = y;
    }
    else
    {
        event.button.button = (Uint8)button;
        event.button.x = x;
        event.button.y = y;
    }
    if (SDL_PushEvent(&event) != 1)
    {
        fprintf(stderr, "window controls input was rejected by SDL\n");
        exit(2);
    }
}


/* EN: Keep press, six motions and release on separate timer turns.
 * RU: Разнести нажатие, шесть движений и отпускание по тактам таймера. */
static Uint32 SDLCALL gesture(Uint32 interval, void *owner)
{
    (void)owner;
    unsigned button = action == 4 ? SDL_BUTTON_MIDDLE : SDL_BUTTON_LEFT;
    if (action == 1 || action == 4)
    {
        if (!sample)
        {
            event_at(SDL_MOUSEBUTTONDOWN, button, start_x, start_y);
        }
        else if (sample <= 6)
        {
            event_at(SDL_MOUSEMOTION, button,
                start_x + (end_x - start_x) * sample / 6, start_y + (end_y - start_y) * sample / 6);
        }
        else
        {
            event_at(SDL_MOUSEBUTTONUP, button, end_x, end_y);
        }
    }
    else
    {
        event_at(sample % 2 ? SDL_MOUSEBUTTONUP : SDL_MOUSEBUTTONDOWN, button, start_x, start_y);
    }
    ++sample;
    if (sample == (action == 2 ? 4 : action == 3 ? 2 : 8))
    {
        SDL_AtomicSet(&busy, 0);
        return 0;
    }
    return interval;
}


/* EN: Read copied input even when a plain text editor goes idle between steps.
 * RU: Читать команды и при отсутствии новых кадров у обычного редактора. */
static Uint32 SDLCALL scan_input(Uint32 interval, void *owner)
{
    (void)owner;
    FILE *proof = fopen("window-proof.txt", "r");
    if (proof)
    {
        int initial = fgetc(proof);
        fclose(proof);
        if (initial == 'P' || initial == 'F')
        {
            SDL_Event event;
            memset(&event, 0, sizeof(event));
            event.type = SDL_QUIT;
            if (SDL_PushEvent(&event) != 1)
            {
                exit(2);
            }
            return 0;
        }
    }
    if (!SDL_AtomicGet(&busy))
    {
        char path[40];
        snprintf(path, sizeof(path), "window-step-%d.txt", sequence + 1);
        FILE *input = fopen(path, "r");
        if (input)
        {
            int ready = fscanf(input, "%d%d%d%d%d", &action, &start_x, &start_y, &end_x, &end_y) == 5;
            fclose(input);
            if (ready)
            {
                ++sequence;
                sample = 0;
                SDL_AtomicSet(&busy, 1);
                if (!SDL_AddTimer(30, gesture, NULL))
                {
                    fprintf(stderr, "window controls timer: %s\n", SDL_GetError());
                    exit(2);
                }
            }
        }
    }
    return interval;
}


/* EN: Start the fixture after SDL presents a real frame.
 * RU: Запустить тест после показа штатного кадра SDL. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *);
    static SDL_TimerID started;
    if (!present_real)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (!present_real)
        {
            exit(2);
        }
    }
    present_real(renderer);
    if (!started)
    {
        started = SDL_AddTimer(20, scan_input, NULL);
        if (!started)
        {
            exit(2);
        }
    }
}

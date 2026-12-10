/* Copyright (c) 2026 bhgv
 * EN: Drive paced SDL2 text and key events and clock the rendered caret stamps.
 * RU: Подавать события SDL2 с заданным темпом и засекать кадры с метками каретки.
 */
#define _GNU_SOURCE /* Resolve the real SDL function with RTLD_NEXT. */
#include <SDL.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CADENCE_SAMPLES = 240 }; /* 96 text, 64 left, 64 up, 16 Shift+Left. */
static Uint64 sent[CADENCE_SAMPLES + 1]; /* Counter values published before posting events. */
static SDL_atomic_t end_ready; /* Window has presented the opening Ctrl+End jump. */
static SDL_atomic_t sent_count; /* Number of published input timestamps. */


/* EN: Post event in order. A nonzero sample identifies a timed caret movement.
 * RU: Передать событие по порядку. Ненулевой sample обозначает замер каретки. */
static void post(SDL_Event *event, int sample)
{
    if (sample)
    {
        sent[sample] = SDL_GetPerformanceCounter();
        SDL_AtomicSet(&sent_count, sample);
    }
    if (SDL_PushEvent(event) != 1)
    {
        fprintf(stderr, "editor cadence: SDL_PushEvent: %s\n", SDL_GetError());
        exit(2);
    }
}


/* EN: Forward a native key transition and its repeat and modifier state.
 * RU: Передать нативное событие клавиши с информацией о повторе и модификаторах. */
static void key(Uint32 type, SDL_Keycode code, Uint16 modifiers, int repeat, int sample)
{
    SDL_Event event = {0};
    event.type = type;
    event.key.keysym.sym = code;
    event.key.keysym.mod = modifiers;
    event.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
    event.key.repeat = repeat;
    post(&event, sample);
}


/* EN: Hold code for count steps, number the repeats after first, and space them at 40 Hz.
 * RU: Удерживать code count шагов, нумеруя события после first, с частотой 40 Гц. */
static void hold(SDL_Keycode code, Uint16 modifiers, int first, int count)
{
    for (int step = 0; step < count; ++step)
    {
        key(SDL_KEYDOWN, code, modifiers, step != 0, first + step + 1);
        SDL_Delay(25);
    }
    key(SDL_KEYUP, code, modifiers, 0, 0);
}


/* EN: Run the fixed input schedule independently of the window's rendering rate.
 * RU: Подать фиксированную последовательность независимо от скорости отрисовки. */
static int SDLCALL exercise(void *unused)
{
    (void)unused;
    key(SDL_KEYDOWN, SDLK_END, KMOD_CTRL, 0, 0);
    key(SDL_KEYUP, SDLK_END, KMOD_CTRL, 0, 0);
    while (!SDL_AtomicGet(&end_ready))
    {
        SDL_Delay(5);
    }
    SDL_Delay(200);
    for (int sample = 1; sample <= 96; ++sample)
    {
        SDL_Event event = {0};
        event.type = SDL_TEXTINPUT;
        event.text.text[0] = (char)('a' + (sample - 1) % 26);
        post(&event, sample);
        SDL_Delay(17);
    }
    SDL_Delay(600);
    hold(SDLK_LEFT, KMOD_NONE, 96, 64);
    SDL_Delay(600);
    hold(SDLK_UP, KMOD_NONE, 160, 64);
    SDL_Delay(600);
    key(SDL_KEYDOWN, SDLK_LSHIFT, KMOD_LSHIFT, 0, 0);
    hold(SDLK_LEFT, KMOD_LSHIFT, 224, 16);
    key(SDL_KEYUP, SDLK_LSHIFT, KMOD_NONE, 0, 0);
    return 0;
}


/* EN: Read renderer's top rows before presentation. Find a stamp after previous and no later than latest.
 * RU: Перед показом прочитать верхние ряды renderer и найти метку после previous и не позже latest. */
static int sample_stamp(SDL_Renderer *renderer, int previous, int latest)
{
    static SDL_Rect location; /* One RGB pixel inside the stamp after discovery. */
    static Uint8 pixels[3 * 1280 * 200]; /* Bounds of the first search. */
    if (location.w)
    {
        Uint8 pixel[3];
        if (!SDL_RenderReadPixels(renderer, &location, SDL_PIXELFORMAT_RGB24, pixel, 3) &&
            pixel[0] == 242 && pixel[1] == 0 && pixel[2] > previous && pixel[2] <= latest)
        {
            return pixel[2];
        }
        return previous;
    }
    SDL_Rect strip = {0, 0, 1280, 200};
    int width = 0, height = 0;
    SDL_GetRendererOutputSize(renderer, &width, &height);
    strip.w = SDL_min(strip.w, width);
    strip.h = SDL_min(strip.h, height);
    if (!strip.w || !strip.h ||
        SDL_RenderReadPixels(renderer, &strip, SDL_PIXELFORMAT_RGB24, pixels, strip.w * 3))
    {
        fprintf(stderr, "editor cadence: SDL_RenderReadPixels: %s\n", SDL_GetError());
        exit(2);
    }
    for (int row = 0; row < strip.h; row += 2)
    {
        for (int column = 0; column < strip.w; column += 2)
        {
            const Uint8 *rgb = pixels + (row * strip.w + column) * 3;
            if (rgb[0] == 242 && rgb[1] == 0 && rgb[2] > previous && rgb[2] <= latest)
            {
                location.x = column;
                location.y = row;
                location.w = 1;
                location.h = 1;
                return rgb[2];
            }
        }
    }
    return previous;
}


/* EN: Submit the production frame, then record the time the new stamped caret reached SDL.
 * RU: Показать кадр и записать время передачи новой каретки SDL. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int started; /* Start one producer on the first frame. */
    static int last; /* Last stamp displayed by the renderer. */
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    int step = last;
    const int latest = SDL_AtomicGet(&sent_count);
    int handshake = 0;
    if (!SDL_AtomicGet(&end_ready))
    {
        handshake = sample_stamp(renderer, 240, 242);
    }
    if (latest > last)
    {
        step = sample_stamp(renderer, last, latest);
    }
    present(renderer);
    if (handshake == 242)
    {
        SDL_AtomicSet(&end_ready, 1);
    }
    if (step > last)
    {
        Uint64 now = SDL_GetPerformanceCounter();
        FILE *out = fopen("editor-cadence.tsv", "a");
        if (!out)
        {
            perror("editor-cadence.tsv");
            exit(2);
        }
        double unit = 1000.0 / (double)SDL_GetPerformanceFrequency();
        while (last < step)
        {
            ++last;
            fprintf(out, "%d\t%.2f\t%d\t%.2f\n", last, (double)(now - sent[last]) * unit,
                step, (double)(now - sent[1]) * unit);
        }
        if (fclose(out))
        {
            exit(2);
        }
    }
    if (!started && handshake >= 241)
    {
        started = 1;
        SDL_Thread *thread = SDL_CreateThread(exercise, "editor-cadence", NULL);
        if (!thread)
        {
            fprintf(stderr, "editor cadence: SDL_CreateThread: %s\n", SDL_GetError());
            exit(2);
        }
        SDL_DetachThread(thread);
    }
}

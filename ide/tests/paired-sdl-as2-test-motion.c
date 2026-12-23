/* Copyright (c) 2026 bhgv
 * EN: Observe a rotating AS2 guest and compound brush pixels in the installed desktop.
 * RU: Проверить вращение гостя AS2 и составную заливку кисти в установленной IDE.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>

#if defined(__riscv) || defined(__aarch64__)
enum {
    MotionMs = 9000,  /* EN/RU: Window on the emulated target / интервал на эмулируемой машине. */
    MotionStepMs = 50, /* EN/RU: Pointer sample cadence / период движения указателя. */
    MinimumPoseChanges = 2 /* EN/RU: Progress on the emulated target / ход анимации в эмуляторе. */
};
#else
enum {
    MotionMs = 4500,  /* EN/RU: Native window for repeated redraws / интервал для повторных показов. */
    MotionStepMs = 3,  /* EN/RU: Pointer sample cadence / период движения указателя. */
    MinimumPoseChanges = 4 /* EN/RU: Repeated native animation / повторное движение в нативном тесте. */
};
#endif
static SDL_atomic_t motion; /* EN/RU: The timer is posting motion / таймер передаёт движения. */


/* EN: Post sustained pointer motion inside the running guest, without a pressed button.
 * RU: Передавать непрерывное движение мыши внутри гостя, без нажатой кнопки. */
static Uint32 SDLCALL move_pointer(Uint32 delay, void *data)
{
    const Uint32 elapsed = SDL_GetTicks() - (Uint32)(uintptr_t)data;
    if (elapsed >= MotionMs)
    {
        SDL_AtomicSet(&motion, 2);
        return 0;
    }
#if defined(__riscv) || defined(__aarch64__)
    /* EN: Bound synthetic input when the emulator has not consumed its previous sample.
     * RU: Не накапливать искусственные события, пока эмулятор не обработал предыдущий отсчёт. */
    if (SDL_HasEvent(SDL_MOUSEMOTION))
    {
        return delay;
    }
#endif
    SDL_Event event = {0};
    event.type = SDL_MOUSEMOTION;
    event.motion.x = 475 + (int)(elapsed % 100);
    event.motion.y = 307 + (int)(elapsed % 51);
    post(&event);
    return delay;
}


/* EN: Hash the green guest pose, disregarding the cursor and the stationary blue brush fill.
 * RU: Сверить позу зелёного гостя, игнорируя указатель и неподвижный синий мазок. */
static Uint32 pose(SDL_Renderer *renderer)
{
    const SDL_Rect region = {425, 217, 240, 230};
    unsigned char pixels[240 * 230 * 3];
    Uint32 hash = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, region.w * 3) == 0)
    {
        for (size_t i = 0; i < sizeof(pixels); i += 3)
        {
            if (pixels[i + 1] > 120 && pixels[i + 1] > pixels[i] + 45 &&
                pixels[i + 1] > pixels[i + 2] + 30)
            {
                hash = (hash * 31 + (Uint32)i) | 1;
            }
        }
    }
    return hash;
}


/* EN: Observe the original fill, the crossing of the brush pieces and the intentional hole.
 * RU: Проверить исходную заливку, перекрытие частей мазка и настоящее отверстие. */
static int solid_brush(SDL_Renderer *renderer)
{
    return pixel(renderer, 310, 202) == 0x245ac4 &&
        pixel(renderer, 369, 202) == 0x245ac4 &&
        pixel(renderer, 417, 202) == 0xffffff &&
        pixel(renderer, 444, 202) == 0x245ac4;
}


/* EN: Count blue centerline pixels in the horizontal and diagonal tracks.
 * The 1000 by 600 guest is fitted to the preview's 338-pixel height at (190, 103).
 * RU: Сосчитать синие пиксели на осевых линиях горизонтального и наклонного мазков.
 * Ролик 1000 на 600 вписан в высоту 338 пикселей с началом в (190, 103). */
static int stroke_pixels(SDL_Renderer *renderer, int diagonal)
{
    int covered = 0;
    for (int position = 160; position <= 460; position += 2)
    {
        const int row = diagonal ? 324 + (position - 140) / 2 : 270;
        const int x = 190 + 338 * position / 600;
        const int y = 103 + 338 * row / 600;
        if (pixel(renderer, x, y) == 0x245ac4)
        {
            ++covered;
        }
    }
    return covered;
}


/* EN: Launch Test SWF through the real Scene palette and inspect presented frames continuously.
 * RU: Запустить Test SWF через штатную палитру сцены и следить за показанными кадрами. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static int changes;
    static Uint32 previous;
    static Uint32 launch;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    switch (phase)
    {
    case 0:
        if (pixel(renderer, 555, 51) == 0xffcb71)
        {
            phase = 1;
            click(620, 43);
        }
        break;
    case 1:
        if (pixel(renderer, 742, 103) == 0x324b61)
        {
            phase = 2;
            launch = SDL_GetTicks();
            click(766, 109);
        }
        break;
    case 2:
        if (pixel(renderer, 193, 157) == 0xffffff &&
            pixel(renderer, 310, 202) == 0x245ac4 && (previous = pose(renderer)) != 0)
        {
            const Uint32 start = SDL_GetTicks();
            fprintf(stderr, "AS2 Test SWF first frame in %u ms\n", start - launch);
            fprintf(stderr, "AS2 movie blue samples %06x %06x %06x %06x\n",
                pixel(renderer, 310, 202), pixel(renderer, 369, 202),
                pixel(renderer, 417, 202), pixel(renderer, 444, 202));
            if (solid_brush(renderer))
            {
                puts("PASS AS2 Test SWF filled overlaps and kept the intentional hole");
            }
            const int horizontal = stroke_pixels(renderer, 0);
            const int diagonal = stroke_pixels(renderer, 1);
            fprintf(stderr, "AS2 movie round brush centerlines %d/151 and %d/151\n", horizontal, diagonal);
            if (horizontal == 151 && diagonal == 151)
            {
                puts("PASS AS2 Test SWF kept the round brush stroke continuous");
            }
            phase = 3;
        }
        break;
    case 3:
        /* EN: Confirm several autonomous video updates before introducing pointer input.
         * RU: Убедиться в смене нескольких кадров ролика до начала движения мыши. */
        {
            const Uint32 current = pose(renderer);
            if (current != 0 && current != previous)
            {
                previous = current;
                ++changes;
            }
            if (changes >= 8)
            {
                const Uint32 start = SDL_GetTicks();
                changes = 0;
                SDL_AtomicSet(&motion, 1);
                if (!SDL_AddTimer(MotionStepMs, move_pointer, (void *)(uintptr_t)start))
                {
                    exit(2);
                }
                phase = 4;
            }
        }
        break;
    case 4:
        if (SDL_AtomicGet(&motion) == 1)
        {
            const Uint32 current = pose(renderer);
            if (current != 0 && current != previous)
            {
                previous = current;
                ++changes;
            }
        }
        else
        {
            fprintf(stderr, "AS2 Test SWF presented %d moving poses during pointer input\n", changes);
            if (changes >= MinimumPoseChanges)
            {
                puts("PASS AS2 Test SWF presented animation during continuous pointer motion");
            }
            click(775, 82);
            phase = 5;
        }
        break;
    case 5:
        if (pixel(renderer, 310, 202) != 0x245ac4 && pixel(renderer, 742, 103) == 0x324b61)
        {
            phase = 6;
            launch = SDL_GetTicks();
            click(766, 109);
        }
        break;
    case 6:
        if (pixel(renderer, 193, 157) == 0xffffff && solid_brush(renderer) && (previous = pose(renderer)) != 0)
        {
            fprintf(stderr, "AS2 Test SWF repeat first frame in %u ms\n", SDL_GetTicks() - launch);
            changes = 0;
            phase = 7;
        }
        break;
    case 7:
        /* EN: Let the restarted guest emit several lines before moving focus to Output.
         * RU: Дать повторно запущенному ролику вывести несколько строк до фокуса Output. */
        {
            const Uint32 current = pose(renderer);
            if (current != 0 && current != previous)
            {
                previous = current;
                ++changes;
            }
            if (changes >= 3 && copy_movie_output(renderer))
            {
                phase = 8;
            }
        }
        break;
    case 8:
        {
            char *output = SDL_GetClipboardText();
            const char *first = output ? strstr(output, "TURN ") : NULL;
            const int copied = first && strstr(first + sizeof("TURN ") - 1, "\nTURN ");
            SDL_free(output);
            if (copied)
            {
                puts("PASS AS2 Test SWF copied successive trace lines from Output");
                close_native_window(renderer);
                phase = 9;
            }
        }
        break;
    default:
        break;
    }
    fflush(stdout);
    present(renderer);
}

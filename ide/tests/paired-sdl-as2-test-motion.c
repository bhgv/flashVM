/* Copyright (c) 2026 bhgv
 * EN: Observe a rotating AS2 guest and compound brush pixels in the installed desktop.
 * RU: Проверить вращение гостя AS2 и составную заливку кисти в установленной IDE.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>

#if defined(__riscv)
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
#if defined(__riscv)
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


/* EN: Launch Test SWF through the real Scene palette and inspect presented frames continuously.
 * RU: Запустить Test SWF через штатную палитру сцены и следить за показанными кадрами. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    static int changes;
    static Uint32 previous;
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
            click(766, 109);
        }
        break;
    case 2:
        if (pixel(renderer, 193, 157) == 0xffffff &&
            pixel(renderer, 310, 202) == 0x245ac4 && (previous = pose(renderer)) != 0)
        {
            const Uint32 start = SDL_GetTicks();
            fprintf(stderr, "AS2 movie blue samples %06x %06x %06x %06x\n",
                pixel(renderer, 310, 202), pixel(renderer, 369, 202),
                pixel(renderer, 417, 202), pixel(renderer, 444, 202));
            if (solid_brush(renderer))
            {
                puts("PASS AS2 Test SWF filled overlaps and kept the intentional hole");
            }
            SDL_AtomicSet(&motion, 1);
            if (!SDL_AddTimer(MotionStepMs, move_pointer, (void *)(uintptr_t)start))
            {
                exit(2);
            }
            phase = 3;
        }
        break;
    case 3:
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
            click(490, 330);
            chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
            phase = 4;
        }
        break;
    case 4:
        if (pixel(renderer, 310, 202) != 0x245ac4)
        {
            close_native_window(renderer);
            phase = 5;
        }
        break;
    default:
        break;
    }
    fflush(stdout);
    present(renderer);
}

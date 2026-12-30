/* Copyright (c) 2026 bhgv
 * EN: Exercise the pinned real SDL2 adapter using its dummy audio driver.
 * RU: Проверить закреплённый реальный SDL2-адаптер с dummy-аудиодрайвером.
 */
#include "pcm_sdl.h"
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <string.h>


/* EN: Open both directions, transfer unaligned byte counts and verify
 * dummy silence. Wait for bounded capture overflow and verify retirement.
 * RU: Открыть оба направления, передать невыровненные байты, проверить
 * тишину dummy. Дождаться переполнения захвата и проверить отказ. */
int main(void)
{
    SDL_SetMainReady();
    if (SDL_setenv("SDL_AUDIODRIVER", "dummy", 1) || SDL_InitSubSystem(SDL_INIT_AUDIO))
    {
        fprintf(stderr, "SDL dummy init: %s\n", SDL_GetError());
        return 1;
    }
    DvmPcmFormat format = {48000, 2};
    DvmPcmStream *input = dvm_pcm_open(&dvm_pcm_sdl, NULL, DVM_PCM_CAPTURE, format);
    DvmPcmStream *output = dvm_pcm_open(&dvm_pcm_sdl, NULL, DVM_PCM_PLAYBACK, format);
    unsigned char pcm[257];
    memset(pcm, 0x7f, sizeof(pcm));
    size_t used = 0;
    int good = input && output &&
        dvm_pcm_recv(input, 0, pcm, sizeof(pcm), &used, NULL, NULL) && used == sizeof(pcm);
    for (size_t i = 0; good && i < sizeof(pcm); ++i)
    {
        good = pcm[i] == 0;
    }
    good = good && dvm_pcm_send(output, 0, pcm, sizeof(pcm), &used, NULL, NULL) &&
        used == sizeof(pcm) && dvm_pcm_send(output, sizeof(pcm), pcm, 3, &used, NULL, NULL) && used == 3;
    /* At 192000 bytes/sec, the 32768-byte capture ring fills in ~171 ms.
     * Drain the three-byte frame suffix before touching the retired backend. */
    SDL_Delay(700);
    good = good && dvm_pcm_recv(input, sizeof(pcm), pcm, 3, &used, NULL, NULL) && used == 3 &&
        !dvm_pcm_recv(input, sizeof(pcm) + 3, pcm, 4, &used, NULL, NULL) && used == 0;
    dvm_pcm_close(input);
    dvm_pcm_close(output);
    void *queue = NULL;
    size_t pending = 0, capacity = 0;
    int paused = 0;
    good = good && dvm_pcm_sdl_queue.open(NULL, format, &queue) &&
        dvm_pcm_sdl_queue.status(queue, &pending, &capacity, &paused) && paused && !pending &&
        capacity == 32768 && dvm_pcm_sdl_queue.submit(queue, pcm, 256) &&
        dvm_pcm_sdl_queue.status(queue, &pending, &capacity, &paused) && paused && pending == 256 &&
        dvm_pcm_sdl_queue.pause(queue, 0);
    SDL_Delay(100);
    good = good && dvm_pcm_sdl_queue.status(queue, &pending, &capacity, &paused) && !paused && !pending &&
        dvm_pcm_sdl_queue.pause(queue, 1) && dvm_pcm_sdl_queue.submit(queue, pcm, 256) &&
        dvm_pcm_sdl_queue.clear(queue) &&
        dvm_pcm_sdl_queue.status(queue, &pending, &capacity, &paused) && paused && !pending;
    if (queue)
    {
        dvm_pcm_sdl_queue.close(queue);
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    if (!good)
    {
        fputs("SDL PCM dummy/overflow contract failed\n", stderr);
    }
    return good ? 0 : 1;
}

/* Copyright (c) 2026 bhgv
 * EN: Serve a PCM device on an explicitly delegated POSIX Styx descriptor.
 * RU: Обслуживать PCM-устройство по явно выданному POSIX-дескриптору Styx.
 */
#include "pcm_tree.h"
#include "drivers/posix/fd.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef DVM_MEDIA_HAS_OSS
#include "pcm_oss.h"
#endif
#ifdef DVM_MEDIA_HAS_SDL
#include "pcm_sdl.h"
#define SDL_MAIN_HANDLED
#include <SDL.h>
#endif


/* EN: Parse a bounded nonnegative integer with no trailing junk.
 * RU: Разобрать ограниченное неотрицательное число без лишних символов. */
static int number(const char *text, unsigned limit, unsigned *out)
{
    char *end = NULL;
    errno = 0;
    unsigned long value = strtoul(text, &end, 10);
    if (*text < '0' || *text > '9' || !end || *end || errno || value > limit)
    {
        return 0;
    }
    *out = (unsigned)value;
    return 1;
}


/* EN: Admit exact format, explicit provider and direction grant. Inherit the
 * connected descriptor; do not listen, probe or fall back to another device.
 * RU: Принять точный формат, явный провайдер и выданные направления.
 * Наследовать подключённый fd; без прослушивания, проб и fallback. */
int main(int argc, char **argv)
{
    unsigned fd;
    DvmPcmFormat format;
    if (argc != 7 || !number(argv[1], INT_MAX, &fd) ||
        !number(argv[4], 192000, &format.rate) || !number(argv[5], 2, &format.channels) ||
        !dvm_pcm_valid(format))
    {
        fputs("usage: disvm-pcm-device FD oss|sdl DEVICE RATE CHANNELS capture|playback|both\n", stderr);
        return 2;
    }
    unsigned directions = !strcmp(argv[6], "capture") ? DVM_PCM_CAPTURE :
        (!strcmp(argv[6], "playback") ? DVM_PCM_PLAYBACK :
        (!strcmp(argv[6], "both") ? DVM_PCM_CAPTURE | DVM_PCM_PLAYBACK : 0));
    if (!directions)
    {
        return 2;
    }
    const DvmPcmDriver *driver = NULL;
    void *state = argv[3];
    const DvmPcmQueueDriver *queue = NULL;
#ifdef DVM_MEDIA_HAS_OSS
    if (!strcmp(argv[2], "oss"))
    {
        driver = &dvm_pcm_oss;
    }
#endif
#ifdef DVM_MEDIA_HAS_SDL
    if (!strcmp(argv[2], "sdl"))
    {
        SDL_SetMainReady();
        if (SDL_InitSubSystem(SDL_INIT_AUDIO))
        {
            fprintf(stderr, "SDL audio unavailable: %s\n", SDL_GetError());
            return 1;
        }
        driver = &dvm_pcm_sdl;
        if (directions & DVM_PCM_PLAYBACK)
        {
            queue = &dvm_pcm_sdl_queue;
        }
        if (!strcmp(argv[3], "-"))
        {
            state = NULL;
        }
    }
#endif
    DvmPcmTree *tree = dvm_pcm_tree_create_queued(driver, state, directions, format, queue);
    if (!tree)
    {
        fputs("PCM provider unavailable or invalid grant\n", stderr);
#ifdef DVM_MEDIA_HAS_SDL
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
#endif
        return 1;
    }
    StyxRpcServer *server = dvm_pcm_tree_serve(tree,
        phyposixfd((int)fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    int started = server != NULL;
    if (server)
    {
        while (styxrpc_server_step(server))
        {
        }
        styxrpc_server_destroy(server);
    }
    dvm_pcm_tree_destroy(tree);
#ifdef DVM_MEDIA_HAS_SDL
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
#endif
    return started ? 0 : 1;
}

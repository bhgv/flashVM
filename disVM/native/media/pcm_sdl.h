/* Copyright (c) 2026 bhgv
 * EN: SDL2 PCM adapter shared across desktop and Android host platforms.
 * RU: PCM-адаптер SDL2 для настольных платформ и Android.
 */
#ifndef DVM_MEDIA_PCM_SDL_H
#define DVM_MEDIA_PCM_SDL_H

#include "pcm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* State is a borrowed optional SDL device name; NULL explicitly selects the
 * default device. The host must initialize SDL_INIT_AUDIO and maintain any
 * OS-required UI/audio permission lifecycle until all streams close. */
extern const DvmPcmDriver dvm_pcm_sdl; /* Borrowed driver table. */

#ifdef __cplusplus
}
#endif
#endif

/* Copyright (c) 2026 bhgv
 * EN: Exact-format SDL2 device adapter; bounded capture ring and playback queue.
 * RU: Адаптер устройства SDL2 с точным форматом, ограниченными очередями.
 */
#include "pcm_sdl.h"
#include <SDL.h>
#include <stdlib.h>
#include <string.h>

#define CAPTURE_BYTES 32768U /* Bounded capture queue per open. */
#define PLAYBACK_BYTES 32768U /* Maximum queued playback bytes per open. */


/* EN: One SDL device; only its capture callback and locked reader touch the ring.
 * RU: Одно устройство SDL; кольцо доступно callback захвата и читателю под lock. */
typedef struct SdlPcm
{
    SDL_AudioDeviceID device;          /* Owned native SDL device. */
    unsigned char ring[CAPTURE_BYTES]; /* Bounded PCM FIFO for capture. */
    size_t read_at;                    /* Offset of oldest unread byte. */
    size_t pending;                    /* Count of unread bytes. */
    int overflow;                      /* Sticky gap, no silent data loss. */
} SdlPcm;


/* EN: Copy one SDL capture block into the ring. SDL serializes this callback
 * with SDL_LockAudioDevice. On overrun retire the capture instead of growing.
 * RU: Скопировать блок захвата в кольцо. SDL сериализует callback с
 * SDL_LockAudioDevice. При переполнении прекратить захват без роста памяти. */
static void SDLCALL capture(void *state, Uint8 *bytes, int length)
{
    SdlPcm *pcm = state;
    if (pcm->overflow || length < 0 || (size_t)length > CAPTURE_BYTES - pcm->pending)
    {
        pcm->overflow = 1;
        return;
    }
    size_t write_at = (pcm->read_at + pcm->pending) % CAPTURE_BYTES;
    size_t count = (size_t)length;
    size_t first = count < CAPTURE_BYTES - write_at ? count : CAPTURE_BYTES - write_at;
    memcpy(pcm->ring + write_at, bytes, first);
    memcpy(pcm->ring, bytes + first, count - first);
    pcm->pending += count;
}


/* EN: Open the selected SDL device for one direction, refusing format changes.
 * The embedding host initialized SDL audio and negotiated OS permissions.
 * RU: Открыть выбранное SDL-устройство одного направления без смены формата.
 * Хост инициализировал аудио SDL и обеспечил разрешения ОС. */
static int sdl_open(void *state, unsigned direction, DvmPcmFormat format, void **handle)
{
    if (!(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO))
    {
        return 0;
    }
    SdlPcm *pcm = calloc(1, sizeof(*pcm));
    if (!pcm)
    {
        return 0;
    }
    SDL_AudioSpec want;
    SDL_AudioSpec have;
    SDL_zero(want);
    SDL_zero(have);
    want.freq = (int)format.rate;
    want.format = AUDIO_S16LSB;
    want.channels = (Uint8)format.channels;
    want.samples = 512;
    if (direction == DVM_PCM_CAPTURE)
    {
        want.callback = capture;
        want.userdata = pcm;
    }
    pcm->device = SDL_OpenAudioDevice((const char *)state, direction == DVM_PCM_CAPTURE,
        &want, &have, 0);
    if (!pcm->device || have.freq != want.freq || have.format != want.format ||
        have.channels != want.channels)
    {
        if (pcm->device)
        {
            SDL_CloseAudioDevice(pcm->device);
        }
        free(pcm);
        return 0;
    }
    SDL_PauseAudioDevice(pcm->device, 0);
    *handle = pcm;
    return 1;
}


/* EN: Read exactly count bytes from the locked ring, observing cancel and
 * device stop. Failure after partial effects retires the enclosing stream.
 * RU: Прочитать ровно count байт из кольца под lock, учитывая отмену и
 * остановку устройства. Ошибка после частичного эффекта прекращает поток. */
static int sdl_recv(void *handle, void *bytes, size_t count, DvmPcmCancel cancel, void *state)
{
    SdlPcm *pcm = handle;
    size_t done = 0;
    while (done < count)
    {
        if ((cancel && cancel(state)) || SDL_GetAudioDeviceStatus(pcm->device) != SDL_AUDIO_PLAYING)
        {
            return 0;
        }
        SDL_LockAudioDevice(pcm->device);
        if (pcm->overflow)
        {
            SDL_UnlockAudioDevice(pcm->device);
            return 0;
        }
        size_t take = count - done < pcm->pending ? count - done : pcm->pending;
        size_t first = take < CAPTURE_BYTES - pcm->read_at ? take : CAPTURE_BYTES - pcm->read_at;
        memcpy((unsigned char *)bytes + done, pcm->ring + pcm->read_at, first);
        memcpy((unsigned char *)bytes + done + first, pcm->ring, take - first);
        pcm->read_at = (pcm->read_at + take) % CAPTURE_BYTES;
        pcm->pending -= take;
        SDL_UnlockAudioDevice(pcm->device);
        done += take;
        if (!take)
        {
            SDL_Delay(2);
        }
    }
    return 1;
}


/* EN: Queue a whole aligned count only within a fixed playback budget.
 * Wait with cancellation while the device drains, not on the serving owner.
 * RU: Поставить целый блок count в пределах бюджета очереди. Ждать с
 * отменой при заполнении, не в потоке владельца сервера. */
static int sdl_send(void *handle, const void *bytes, size_t count, DvmPcmCancel cancel, void *state)
{
    SdlPcm *pcm = handle;
    if (count > PLAYBACK_BYTES)
    {
        return 0;
    }
    for (;;)
    {
        if ((cancel && cancel(state)) || SDL_GetAudioDeviceStatus(pcm->device) != SDL_AUDIO_PLAYING)
        {
            return 0;
        }
        if (SDL_GetQueuedAudioSize(pcm->device) <= PLAYBACK_BYTES - count)
        {
            return SDL_QueueAudio(pcm->device, bytes, (Uint32)count) == 0;
        }
        SDL_Delay(2);
    }
}


/* EN: Stop the SDL device, synchronize its callback, release the handle.
 * RU: Остановить SDL-устройство, дождаться callback, освободить handle. */
static void sdl_close(void *handle)
{
    SdlPcm *pcm = handle;
    SDL_CloseAudioDevice(pcm->device);
    free(pcm);
}

const DvmPcmDriver dvm_pcm_sdl = {sdl_open, sdl_recv, sdl_send, sdl_close};

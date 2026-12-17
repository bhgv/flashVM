/* Copyright (c) 2026 bhgv
 * EN: Linux SDL2 capture with an owner-drained, timestamped PCM ring.
 * RU: Захват SDL2 в Linux с очередью PCM и метками времени для потока-владельца.
 */
#include "sdl_microphone.h"
#include "../../../ports/monotonic_port.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FVM_MICROPHONE_RING_DIVISOR 4U    /* Store at most one quarter second of captured samples. */
#define FVM_MICROPHONE_RING_FRAMES (FVM_AVM1_MICROPHONE_HIGH_HZ / FVM_MICROPHONE_RING_DIVISOR)
#define FVM_MICROPHONE_SMALL_BLOCK 256U   /* Requested device quantum at the lower sample rates. */
#define FVM_MICROPHONE_LARGE_BLOCK 512U   /* Requested quantum at the upper sample rates. */
#define FVM_MICROPHONE_MS_PER_SECOND 1000.0 /* Convert the monotonic clock to seconds. */
#define FVM_MICROPHONE_GAP_MS 250.0       /* Rebase the sample clock after a full ring's worth of lost time. */


/* EN: Separate native device ownership from the ring shared with SDL's callback.
 * RU: Отделить владение устройством от кольцевой очереди обработчика SDL. */
struct FVM_SdlMicrophone
{
    const char *name;          /* Borrowed SDL input name; null selects the default. */
    SDL_AudioDeviceID device;  /* Owned capture device, or zero when stopped. */
    unsigned int hz;           /* Requested S16 mono sample rate while device is active. */
    unsigned int capacity;     /* Ring size in sample frames for the active rate. */
    unsigned int cursor;       /* Callback's next write position, under the audio lock. */
    unsigned int queued;       /* Retained sample frames, under the audio lock. */
    double samples_written;   /* Sample clock advances even when old frames are discarded. */
    double origin_ms;          /* Monotonic time of sample zero, in milliseconds. */
    int clocked;               /* Origin is valid. */
    int was_running;          /* Owner has opened capture since the last mute marker. */
    Sint16 ring[FVM_MICROPHONE_RING_FRAMES]; /* Native-endian samples accessible under the audio lock. */
};


/* EN: Copy one SDL callback buffer into the bounded ring. No VM calls on the capture thread.
 * RU: Скопировать буфер SDL в ограниченную очередь. Поток захвата не вызывает VM. */
static void capture_pcm(void *userdata, Uint8 *bytes, int size)
{
    FVM_SdlMicrophone *capture = (FVM_SdlMicrophone *)userdata;
    unsigned int frames, keep, skip, at, first;
    double now;
    if (size <= 0)
    {
        return;
    }
    frames = (unsigned int)size / sizeof(Sint16);
    if (!frames)
    {
        return;
    }
    if (fvm_port_monotonic_ms(&now) && (!capture->clocked || now - (capture->origin_ms +
        (capture->samples_written + frames) * FVM_MICROPHONE_MS_PER_SECOND / capture->hz) > FVM_MICROPHONE_GAP_MS))
    {
        capture->origin_ms = now - frames * FVM_MICROPHONE_MS_PER_SECOND / capture->hz;
        capture->clocked = 1;
        capture->samples_written = 0;
        capture->queued = 0;
        capture->cursor = 0;
    }
    keep = frames > capture->capacity ? capture->capacity : frames;
    skip = frames - keep;
    at = (capture->cursor + skip % capture->capacity) % capture->capacity;
    first = capture->capacity - at;
    if (first > keep)
    {
        first = keep;
    }
    memcpy(capture->ring + at, bytes + skip * sizeof(Sint16), first * sizeof(Sint16));
    memcpy(capture->ring, bytes + (skip + first) * sizeof(Sint16), (keep - first) * sizeof(Sint16));
    capture->cursor = (at + keep) % capture->capacity;
    capture->queued += keep;
    if (capture->queued > capture->capacity)
    {
        capture->queued = capture->capacity;
    }
    capture->samples_written += frames;
}


/* EN: Start a fresh mono capture clock at hz; SDL owns any device format conversion.
 * RU: Запустить новые часы моно с частотой hz. Формат устройства преобразует SDL. */
static FVM_Result start_capture(FVM_SdlMicrophone *capture, unsigned int hz)
{
    SDL_AudioSpec desired, effective;
    SDL_zero(desired);
    desired.freq = (int)hz;
    desired.channels = 1;
    desired.format = AUDIO_S16SYS;
    desired.samples = hz <= FVM_AVM1_MICROPHONE_DEFAULT_HZ ? FVM_MICROPHONE_SMALL_BLOCK : FVM_MICROPHONE_LARGE_BLOCK;
    desired.callback = capture_pcm;
    desired.userdata = capture;
    capture->device = SDL_OpenAudioDevice(capture->name, 1, &desired, &effective, SDL_AUDIO_ALLOW_SAMPLES_CHANGE);
    if (!capture->device || effective.freq != desired.freq || effective.channels != desired.channels ||
        effective.format != desired.format)
    {
        fvm_sdl_microphone_suspend(capture);
        return FVM_NOT_FOUND;
    }
    capture->hz = hz;
    capture->capacity = hz / FVM_MICROPHONE_RING_DIVISOR;
    capture->cursor = 0;
    capture->queued = 0;
    capture->samples_written = 0;
    capture->clocked = 0;
    capture->was_running = 1;
    SDL_PauseAudioDevice(capture->device, 0);
    return FVM_OK;
}


/* EN: Copy the earliest available samples to an owner buffer before releasing SDL's lock.
 * RU: Скопировать самые ранние отсчёты в буфер владельца до снятия замка SDL. */
static void take_block(FVM_SdlMicrophone *capture, Sint16 *samples, FVM_MediaFrame *frame)
{
    unsigned int at, first, count;
    SDL_LockAudioDevice(capture->device);
    count = capture->queued > FVM_AVM1_MICROPHONE_MAX_SAMPLES ? FVM_AVM1_MICROPHONE_MAX_SAMPLES : capture->queued;
    at = (capture->cursor + capture->capacity - capture->queued) % capture->capacity;
    first = capture->capacity - at;
    if (first > count)
    {
        first = count;
    }
    memcpy(samples, capture->ring + at, first * sizeof(Sint16));
    memcpy(samples + first, capture->ring, (count - first) * sizeof(Sint16));
    frame->has_timestamp = capture->clocked;
    if (capture->clocked)
    {
        frame->seconds = capture->origin_ms / FVM_MICROPHONE_MS_PER_SECOND +
            (capture->samples_written - capture->queued) / capture->hz;
    }
    capture->queued -= count;
    SDL_UnlockAudioDevice(capture->device);
    frame->kind = FVM_MEDIA_AUDIO;
    frame->data = (const unsigned char *)samples;
    frame->sample_rate = capture->hz;
    frame->channels = 1;
    frame->samples = count;
    frame->size = count * sizeof(Sint16);
}


/* EN/RU: See sdl_microphone.h. / См. sdl_microphone.h. */
FVM_Result fvm_sdl_microphone_list(void)
{
    int i, count;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
    {
        return FVM_UNSUPPORTED;
    }
    count = SDL_GetNumAudioDevices(1);
    for (i = 0; i < count; ++i)
    {
        const char *name = SDL_GetAudioDeviceName(i, 1);
        if (name)
        {
            puts(name);
        }
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return count < 0 ? FVM_UNSUPPORTED : FVM_OK;
}


/* [GC:] EN/RU: See sdl_microphone.h. / См. sdl_microphone.h. */
FVM_Result fvm_sdl_microphone_open(FVM_Context *context, const char *device, FVM_SdlMicrophone **out)
{
    FVM_SdlMicrophone *capture;
    FVM_Result result;
    *out = 0;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
    {
        return FVM_UNSUPPORTED;
    }
    capture = (FVM_SdlMicrophone *)calloc(1, sizeof(*capture));
    if (!capture)
    {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return FVM_OUT_OF_MEMORY;
    }
    capture->name = strcmp(device, "default") == 0 ? 0 : device;
    result = fvm_avm1_set_microphone_source(context, device);
    if (result != FVM_OK)
    {
        fvm_sdl_microphone_close(capture);
        return result;
    }
    *out = capture;
    return FVM_OK;
}


/* [GC:] EN/RU: See sdl_microphone.h. / См. sdl_microphone.h. */
FVM_Result fvm_sdl_microphone_poll(FVM_SdlMicrophone *capture, FVM_Context *context,
    FVM_MicrophoneReferenceQuery playback, void *userdata)
{
    FVM_Result result;
    unsigned int desired;
    FVM_MediaFrame frame;
    Sint16 samples[FVM_AVM1_MICROPHONE_MAX_SAMPLES];
    if (!capture)
    {
        return FVM_OK;
    }
    result = fvm_avm1_microphone_rate(context, &desired);
    if (result != FVM_OK)
    {
        return result;
    }
    if (capture->device && SDL_GetAudioDeviceStatus(capture->device) == SDL_AUDIO_STOPPED)
    {
        return FVM_NOT_FOUND;
    }
    if (capture->device && capture->hz != desired)
    {
        fvm_sdl_microphone_suspend(capture);
    }
    if (!desired)
    {
        if (capture->was_running)
        {
            capture->was_running = 0;
            return fvm_avm1_microphone_frame(context, 0);
        }
        return FVM_OK;
    }
    if (!capture->device)
    {
        result = start_capture(capture, desired);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    memset(&frame, 0, sizeof(frame));
    take_block(capture, samples, &frame);
    if (frame.samples && playback && fvm_microphone_echo_enabled(context))
    {
        FVM_MicrophoneReference reference;
        reference.count = 0;
        playback(userdata, &reference);
        return fvm_microphone_echo_frame(context, &frame, &reference);
    }
    return frame.samples ? fvm_avm1_microphone_frame(context, &frame) : FVM_OK;
}


/* EN/RU: See sdl_microphone.h. / См. sdl_microphone.h. */
void fvm_sdl_microphone_suspend(FVM_SdlMicrophone *capture)
{
    if (capture && capture->device)
    {
        SDL_CloseAudioDevice(capture->device);
        capture->device = 0;
    }
}


/* EN/RU: See sdl_microphone.h. / См. sdl_microphone.h. */
void fvm_sdl_microphone_close(FVM_SdlMicrophone *capture)
{
    if (capture)
    {
        fvm_sdl_microphone_suspend(capture);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        free(capture);
    }
}

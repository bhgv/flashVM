/* Copyright (c) 2026 bhgv
 * EN: Keep a bounded low-rate reference from accepted stereo playback.
 * RU: Хранить ограниченный низкочастотный образец подтверждённого стереовывода.
 */

#define FVM_DESKTOP_ECHO_DECIMATION (FVM_DESKTOP_AUDIO_RATE / FVM_MICROPHONE_ECHO_RATE) /* Frames per averaged sample. */
#define FVM_DESKTOP_ECHO_AGE_MS (FVM_MICROPHONE_ECHO_HISTORY * 1000U / FVM_MICROPHONE_ECHO_RATE) /* Reference lifetime. */


/* EN: Average each group of playback frames before adding it to the reference ring.
 * RU: Усреднить группу кадров воспроизведения перед записью в кольцевую очередь. */
static void remember_echo(FVM_DesktopAudio *audio, const short *pcm, size_t frames)
{
    size_t i;
    for (i = 0; i < frames; ++i)
    {
        const size_t at = i * FVM_DESKTOP_AUDIO_CHANNELS;
        audio->echo_sum += (long)pcm[at] + pcm[at + 1U];
        if (++audio->echo_phase == FVM_DESKTOP_ECHO_DECIMATION)
        {
            audio->echo.samples[audio->echo_cursor] = (short)(audio->echo_sum /
                (long)(FVM_DESKTOP_ECHO_DECIMATION * FVM_DESKTOP_AUDIO_CHANNELS));
            audio->echo_cursor = (audio->echo_cursor + 1U) % FVM_MICROPHONE_ECHO_HISTORY;
            if (audio->echo.count < FVM_MICROPHONE_ECHO_HISTORY)
            {
                ++audio->echo.count;
            }
            audio->echo_phase = 0;
            audio->echo_sum = 0;
        }
    }
    if (frames)
    {
        audio->echo_written = SDL_GetTicks();
    }
}


/* EN: Exclude samples still queued for playback and return the older retained history.
 * RU: Исключить отсчёты, ещё стоящие в очереди, и вернуть более ранний звук. */
void fvm_desktop_audio_echo_reference(void *userdata, FVM_MicrophoneReference *out)
{
    FVM_DesktopAudio *audio = (FVM_DesktopAudio *)userdata;
    size_t queued = 0;
    out->count = 0;
    if (!audio->mutex || SDL_LockMutex(audio->mutex) != 0)
    {
        return;
    }
    if (!audio->echo_paused && audio->echo.count &&
        SDL_GetTicks() - audio->echo_written <= FVM_DESKTOP_ECHO_AGE_MS &&
        audio->queue_backend.queued(audio->queue_backend.userdata, &queued) == FVM_OK)
    {
        const size_t waiting = queued / FVM_DESKTOP_ECHO_DECIMATION + (queued % FVM_DESKTOP_ECHO_DECIMATION != 0);
        if (waiting < audio->echo.count)
        {
            const size_t start = (audio->echo_cursor + FVM_MICROPHONE_ECHO_HISTORY - audio->echo.count) %
                FVM_MICROPHONE_ECHO_HISTORY;
            size_t first = FVM_MICROPHONE_ECHO_HISTORY - start;
            out->count = audio->echo.count - waiting;
            if (first > out->count)
            {
                first = out->count;
            }
            memcpy(out->samples, audio->echo.samples + start, first * sizeof(short));
            memcpy(out->samples + first, audio->echo.samples, (out->count - first) * sizeof(short));
        }
    }
    SDL_UnlockMutex(audio->mutex);
}

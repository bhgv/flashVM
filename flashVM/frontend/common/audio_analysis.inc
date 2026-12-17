/* Copyright (c) 2026 bhgv
 * EN: Keep the newest accepted PCM and copy it only to the admitted movie.
 * RU: Сохранять последние принятые PCM и передавать их только допущенному фильму.
 */


/* EN: Retain the newest frames from a successful queue write under the producer mutex.
 * RU: Сохранить последние кадры подтверждённой записи под мьютексом производителя. */
static void remember_analysis(FVM_DesktopAudio *audio, const short *pcm, size_t frames)
{
    size_t kept = frames < FVM_DESKTOP_AUDIO_ANALYSIS_INPUT ? frames : FVM_DESKTOP_AUDIO_ANALYSIS_INPUT;
    size_t previous = FVM_DESKTOP_AUDIO_ANALYSIS_INPUT - kept;
    if (frames && !audio->analysis_restricted)
    {
        memmove(audio->analysis_pcm, audio->analysis_pcm + kept * FVM_DESKTOP_AUDIO_CHANNELS,
            previous * FVM_DESKTOP_AUDIO_CHANNELS * sizeof(short));
        memcpy(audio->analysis_pcm + previous * FVM_DESKTOP_AUDIO_CHANNELS,
            pcm + (frames - kept) * FVM_DESKTOP_AUDIO_CHANNELS, kept * FVM_DESKTOP_AUDIO_CHANNELS * sizeof(short));
    }
    audio->analysis_nonempty = audio->analysis_nonempty || frames != 0;
}


/* EN: Resample the admitted latest stereo window at the nominal Player 9 rate.
 * RU: Преобразовать последнее разрешённое стереоокно к номинальной частоте Player 9. */
static void resample_analysis(const short *pcm, short *out)
{
    const size_t last = (FVM_DESKTOP_AUDIO_ANALYSIS_INPUT - 1U) * FVM_SOUND_ANALYSIS_RATE;
    size_t i;
    for (i = 0; i < FVM_SOUND_ANALYSIS_FRAMES; ++i)
    {
        size_t scaled = last - (FVM_SOUND_ANALYSIS_FRAMES - 1U - i) * FVM_DESKTOP_AUDIO_RATE;
        size_t first = scaled / FVM_SOUND_ANALYSIS_RATE;
        size_t tail = scaled % FVM_SOUND_ANALYSIS_RATE;
        size_t channel;
        for (channel = 0; channel < FVM_DESKTOP_AUDIO_CHANNELS; ++channel)
        {
            size_t at = first * FVM_DESKTOP_AUDIO_CHANNELS + channel;
            double value = pcm[at];
            if (tail)
            {
                value += (pcm[at + FVM_DESKTOP_AUDIO_CHANNELS] - value) * tail / FVM_SOUND_ANALYSIS_RATE;
            }
            out[i * FVM_DESKTOP_AUDIO_CHANNELS + channel] = (short)value;
        }
    }
}


/* [GC:] EN: Bind the protection decision and snapshot copy to the same serialized output epoch.
 * RU: Выполнить проверку доступа и копирование в одном защищённом состоянии вывода. */
static FVM_Result snapshot_analysis(FVM_Object *root, FVM_SoundAnalysis *out, void *raw)
{
    FVM_DesktopAudio *audio = (FVM_DesktopAudio *)raw;
    if (SDL_LockMutex(audio->mutex) != 0)
    {
        return FVM_ERROR;
    }
    out->restricted = audio->analysis_nonempty && (audio->analysis_restricted || !audio->analysis_root || root != audio->analysis_root);
    if (!out->restricted && audio->analysis_nonempty)
    {
        resample_analysis(audio->analysis_pcm, out->pcm);
    }
    SDL_UnlockMutex(audio->mutex);
    return FVM_OK;
}

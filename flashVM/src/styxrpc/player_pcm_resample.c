/* Copyright (c) 2026 bhgv
 * EN: Continuous rational averaging for remote microphone PCM.
 * RU: Непрерывное рациональное усреднение PCM удалённого микрофона.
 */
#include "player_pcm_resample.h"


/* EN/RU: Contract in player_pcm_resample.h. / Контракт в player_pcm_resample.h. */
size_t fvm_paired_mic_convert(FVM_PairedMicGrid *grid, const short *input,
    size_t frames, unsigned channels, unsigned src_rate, unsigned dst_rate,
    short *output, size_t capacity)
{
    size_t count = 0;
    size_t i;
    if (!grid || !input || !output || !dst_rate || src_rate < dst_rate ||
        src_rate > 192000U || (channels != 1 && channels != 2) ||
        grid->filled >= src_rate || frames > 1920U ||
        (grid->filled + (uint64_t)frames * dst_rate) / src_rate > capacity)
    {
        return 0;
    }
    for (i = 0; i < frames; ++i)
    {
        long sample = input[i * channels];
        unsigned remaining = dst_rate;
        if (channels == 2)
        {
            sample = (sample + input[i * channels + 1U]) / 2L;
        }
        while (remaining)
        {
            unsigned room = src_rate - (unsigned)grid->filled;
            unsigned take = remaining < room ? remaining : room;
            grid->sum += (int64_t)sample * take;
            grid->filled += take;
            remaining -= take;
            if (grid->filled == src_rate)
            {
                output[count++] = (short)(grid->sum / (int64_t)src_rate);
                grid->filled = 0;
                grid->sum = 0;
            }
        }
    }
    return count;
}

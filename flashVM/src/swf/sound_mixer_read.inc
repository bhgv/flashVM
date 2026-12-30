/* Copyright (c) 2026 bhgv
 * EN: Apply source conversion and combine bounded native mixer slices.
 * RU: Преобразование исходных кадров и смешивание ограниченных блоков PCM.
 */


/* Pull/map one styled source frame. The owned voice decoder cannot fail with these validated
 * arguments. */
static bool source_frame(FVM_SWFSoundMixerSlot &slot, unsigned int output_channels, long *out)
{
    short raw[FVM_SWF_SOUND_MIXER_CHANNELS];
    size_t received = 0;
    fvm_swf_sound_voice_read(slot.voice, 1, raw, FVM_SWF_SOUND_MIXER_CHANNELS, &received);
    if (!received)
    {
        return false;
    }
    if (output_channels == FVM_SWF_SOUND_MONO_CHANNELS && !slot.script_instance && !slot.clip_scope)
    {
        long sum = slot.source_channels == FVM_SWF_SOUND_MONO_CHANNELS
                       ? (long)raw[0] * (long)FVM_SWF_SOUND_MIXER_CHANNELS
                       : (long)raw[0] + raw[1];
        /* Define negative rounding explicitly even on pre-C++11 signed-division implementations. */
        long magnitude = sum < 0 ? -sum : sum;
        long average = magnitude / (long)FVM_SWF_SOUND_MIXER_CHANNELS;
        out[0] = sum < 0 ? -average : average;
        out[1] = out[0];
    }
    else
    {
        out[0] = raw[0];
        out[1] = slot.source_channels == FVM_SWF_SOUND_MONO_CHANNELS ? raw[0] : raw[1];
    }
    return true;
}


/* EN: Keep enough signed-long headroom to sum the largest voice set plus
 * existing PCM. An extreme compounded matrix can exceed this accumulator.
 * RU: Сохранить запас signed long для суммы всех голосов и готового PCM.
 * Составная матрица с очень большим усилением может превысить этот диапазон. */
static long bounded_contribution(double value)
{
    const long limit = LONG_MAX / (FVM_SWF_SOUND_MIXER_MAX_VOICES + 1U);
    return value < -static_cast<double>(limit) ? -limit :
        value > static_cast<double>(limit) ? limit : static_cast<long>(value);
}


/* EN: Track a contribution's absolute PCM peak on the normalized script scale.
 * RU: Сохранить абсолютный пик вклада PCM на нормированной шкале сценария. */
static void measure_peak(double value, double &peak)
{
    const double level = (value < 0 ? -value : value) / -FVM_SWF_SOUND_SHORT_MIN;
    if (level > peak)
    {
        peak = level > 1 ? 1 : level;
    }
}


/* EN: Route a styled frame through the stereo matrix before final mix saturation.
 * RU: Направить подготовленный кадр через матрицу стерео до ограничения суммы. */
static void add_frame(FVM_SWFSoundMixerSlot &slot, unsigned int channels, double left, double right,
    double release, long *sum)
{
    if (slot.script_instance || slot.clip_scope)
    {
        const double left_in = left;
        left = left_in * slot.gains[FVM_SCRIPT_SOUND_LL] + right * slot.gains[FVM_SCRIPT_SOUND_LR];
        right = left_in * slot.gains[FVM_SCRIPT_SOUND_RL] + right * slot.gains[FVM_SCRIPT_SOUND_RR];
        if (slot.script_instance)
        {
            measure_peak(left * release, slot.left_peak);
            measure_peak(right * release, slot.right_peak);
        }
        if (channels == FVM_SWF_SOUND_MONO_CHANNELS)
        {
            left = (left + right) * 0.5;
        }
    }
    sum[0] += bounded_contribution(left * release);
    if (channels != FVM_SWF_SOUND_MONO_CHANNELS)
    {
        sum[1] += bounded_contribution(right * release);
    }
}


/* EN: Settle the input frames crossed by the conversion phase. An open
 * stream preserves unresolved advances until its required samples arrive.
 * RU: Продвинуть входные кадры, пересечённые фазой. Открытый поток
 * сохраняет незавершённое продвижение до прихода нужных сэмплов. */
static void advance_source(FVM_SWFSoundMixerSlot &slot, unsigned int channels, unsigned long rate, bool open)
{
    while (slot.phase >= rate && slot.left_valid && (slot.right_valid || !open))
    {
        slot.phase -= rate;
        slot.left_valid = slot.right_valid;
        if (slot.left_valid)
        {
            for (unsigned int channel = 0; channel < FVM_SWF_SOUND_MIXER_CHANNELS; ++channel)
            {
                slot.left[channel] = slot.right[channel];
            }
            slot.right_valid = source_frame(slot, channels, slot.right);
        }
    }
}


/* EN: Add a converted voice to the current sum using exact rational phase.
 * A progressive rate-converted voice waits for interpolation input and holds
 * its final sample only after sealing. With equal rates, channel conversion
 * needs no interpolation lookahead: emit the exact last sample now.
 * RU: Добавить преобразованный голос к сумме в точной рациональной фазе.
 * Потоковый голос при разных частотах ждёт сэмпл для интерполяции и
 * удерживает последний только после закрытия. При равных частотах
 * преобразование каналов не требует lookahead: выдать последний сразу. */
static bool converted_slice(FVM_SWFSoundMixer *mixer, FVM_SWFSoundMixerSlot &slot, size_t frames)
{
    unsigned int channels = mixer->info.channels;
    unsigned long rate = mixer->info.sample_rate;
    const bool open = slot.streaming && fvm_script_sound_voice_stream_open(slot.voice);
    if (!slot.ready)
    {
        slot.left_valid = source_frame(slot, channels, slot.left);
        slot.right_valid = slot.left_valid && source_frame(slot, channels, slot.right);
        slot.ready = true;
    }
    else if (slot.streaming && slot.left_valid && !slot.right_valid)
    {
        slot.right_valid = source_frame(slot, channels, slot.right);
        advance_source(slot, channels, rate, open);
    }
    for (size_t frame = 0; frame < frames && slot.left_valid; ++frame)
    {
        if (open && !slot.right_valid && (slot.source_rate != rate || slot.phase))
        {
            break;
        }
        double samples[FVM_SWF_SOUND_MIXER_CHANNELS];
        for (unsigned int channel = 0; channel < FVM_SWF_SOUND_MIXER_CHANNELS; ++channel)
        {
            long left = slot.left[channel];
            long right = slot.right_valid ? slot.right[channel] : left;
            /* Products fit exactly in a double, avoiding non-C++98 64-bit integer extensions.
             * One final division/truncation rounds this voice toward zero before wide summation. */
            samples[channel] = ((double)left * (rate - slot.phase) + (double)right * slot.phase) / rate;
        }
        const double release = slot.release_frames ? (double)(slot.release_left - 1) / (slot.release_frames - 1) : 1.0;
        add_frame(slot, channels, samples[0], samples[1], release, mixer->sum + frame * channels);
        if (slot.release_frames && --slot.release_left == 0)
        {
            return false; /* The final release frame is exactly zero in every channel. */
        }
        slot.phase += slot.source_rate;
        advance_source(slot, channels, rate, open);
    }
    return slot.left_valid;
}


/* EN: Saturate the routed output before narrowing to one signed sample.
 * RU: Ограничить результат матрицы перед преобразованием в отсчёт. */
static short saturate_master(double value)
{
    if (value >= FVM_SWF_SOUND_SHORT_MAX)
    {
        return FVM_SWF_SOUND_SHORT_MAX;
    }
    if (value <= FVM_SWF_SOUND_SHORT_MIN)
    {
        return FVM_SWF_SOUND_SHORT_MIN;
    }
    return value == value ? static_cast<short>(value) : 0;
}


/* Mix in bounded passes: wide addition precedes one final saturation, independent of voice order.
 */
static FVM_Result
mixer_read(FVM_SWFSoundMixer *mixer, size_t frames, short *out, size_t capacity, size_t *written, bool additive)
{
    if (!written)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *written = 0;
    if (!mixer || frames > capacity / mixer->info.channels || (frames && !out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (frames)
    {
        for (size_t i = 0; i < mixer->slots.size(); ++i)
        {
            mixer->slots[i].left_peak = mixer->slots[i].right_peak = 0;
        }
    }
    size_t at = 0;
    while (at < frames)
    {
        size_t count = frames - at;
        if (count > FVM_SWF_SOUND_MIXER_CHUNK)
        {
            count = FVM_SWF_SOUND_MIXER_CHUNK;
        }
        size_t values = count * mixer->info.channels;
        for (size_t j = 0; j < values; ++j)
        {
            mixer->sum[j] = additive ? out[at * mixer->info.channels + j] : 0;
        }
        for (size_t i = 0; i < mixer->slots.size(); ++i)
        {
            FVM_SWFSoundVoice *voice = mixer->slots[i].voice;
            if (!voice || mixer->slots[i].held)
            {
                continue;
            }
            if (mixer->slots[i].converted)
            {
                if (!converted_slice(mixer, mixer->slots[i], count))
                {
                    retire(mixer, i);
                }
                continue;
            }
            size_t received = 0;
            /* Owned, validated geometry makes read infallible here; short tails are silence. */
            fvm_swf_sound_voice_read(voice, count, mixer->source, values, &received);
            FVM_SWFSoundMixerSlot &slot = mixer->slots[i];
            bool released = false;
            for (size_t frame = 0; frame < received / mixer->info.channels; ++frame)
            {
                const double release = slot.release_frames ? (double)(slot.release_left - 1) /
                    (slot.release_frames - 1) : 1.0;
                const size_t j = frame * mixer->info.channels;
                const short right = mixer->info.channels == FVM_SWF_SOUND_MONO_CHANNELS ?
                    mixer->source[j] : mixer->source[j + 1];
                add_frame(slot, mixer->info.channels, mixer->source[j], right, release, mixer->sum + j);
                if (slot.release_frames && --slot.release_left == 0)
                {
                    released = true;
                    break;
                }
            }
            FVM_SWFSoundVoiceInfo progress;
            progress.struct_size = sizeof(progress);
            fvm_swf_sound_voice_info(voice, &progress);
            if (progress.finished || released)
            {
                retire(mixer, i);
            }
        }
        short *dest = out + at * mixer->info.channels;
        for (size_t j = 0; j < values; j += mixer->info.channels)
        {
            const bool stereo = mixer->info.channels == FVM_SWF_SOUND_STEREO_CHANNELS;
            const double left = mixer->sum[j], right = stereo ? mixer->sum[j + 1] : left;
            const double routed_left = left * mixer->master[FVM_SCRIPT_SOUND_LL] +
                right * mixer->master[FVM_SCRIPT_SOUND_LR];
            const double routed_right = left * mixer->master[FVM_SCRIPT_SOUND_RL] +
                right * mixer->master[FVM_SCRIPT_SOUND_RR];
            dest[j] = saturate_master(stereo ? routed_left : (routed_left + routed_right) * 0.5);
            if (stereo)
            {
                dest[j + 1] = saturate_master(routed_right);
            }
        }
        at += count;
    }
    *written = frames * mixer->info.channels;
    return FVM_OK;
}


/* Preserve legacy zero-base output, including silence after the last prepared voice. */
extern "C" FVM_Result
fvm_swf_sound_mixer_read(FVM_SWFSoundMixer *mixer, size_t frames, short *out, size_t capacity, size_t *written)
{
    return mixer_read(mixer, frames, out, capacity, written, false);
}


/* Add all native event voices to caller PCM in wide precision before the only clipping pass. */
extern "C" FVM_Result
fvm_swf_sound_mixer_add(FVM_SWFSoundMixer *mixer, size_t frames, short *pcm, size_t capacity, size_t *written)
{
    return mixer_read(mixer, frames, pcm, capacity, written, true);
}


/* Clamp source repeats before multiplication; large authored durations never lose low bits. */
static size_t source_horizon(const FVM_SWFSoundVoiceInfo &info, size_t bound)
{
    if (info.finished)
    {
        return 0;
    }
    size_t remaining = info.frames_per_play - info.frame_in_play;
    if (remaining >= bound)
    {
        return bound;
    }
    unsigned int repeats = info.play_count - info.play_index - 1;
    if (repeats)
    {
        size_t room = bound - remaining;
        if (info.frames_per_play > room / repeats)
        {
            return bound;
        }
        remaining += info.frames_per_play * repeats;
    }
    return remaining;
}


/* EN: Observe a single slot on the live conversion grid, bounded by maximum.
 * Neither source lookahead nor release phase is advanced.
 * RU: Прочитать горизонт одного голоса на текущей сетке, до maximum кадров.
 * Не продвигает ни отсчёты, ни фазу затухания. */
static FVM_Result slot_horizon(const FVM_SWFSoundMixer *mixer,
    const FVM_SWFSoundMixerSlot &slot, size_t maximum, size_t &count)
{
    count = 0;
    if (!slot.voice || slot.held)
    {
        return FVM_OK;
    }
    FVM_SWFSoundVoiceInfo info;
    info.struct_size = sizeof(info);
    FVM_Result result = fvm_swf_sound_voice_info(slot.voice, &info);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!slot.converted)
    {
        count = source_horizon(info, maximum);
    }
    else
    { /* Products stay exact below 2^53 under the public rate/horizon bounds. */
        size_t bound = (size_t)((double)maximum * slot.source_rate / mixer->info.sample_rate) +
                       FVM_SWF_SOUND_MIXER_HORIZON_GUARD;
        size_t source = source_horizon(info, bound);
        if (slot.ready)
        {
            if (slot.left_valid && source < bound)
            {
                ++source;
            }
            if (slot.right_valid && source < bound)
            {
                ++source;
            }
        }
        if (source && slot.streaming && slot.source_rate != mixer->info.sample_rate &&
            fvm_script_sound_voice_stream_open(slot.voice))
        {
            --source; /* At different rates, retain the last input sample as lookahead. */
        }
        double numerator = (double)source * mixer->info.sample_rate - slot.phase;
        if (numerator > 0)
        {
            double frames = numerator / slot.source_rate;
            count = frames >= maximum ? maximum : (size_t)frames;
            if (count < maximum && (double)count * slot.source_rate < numerator)
            {
                ++count;
            }
        }
    }
    if (slot.release_frames && count > slot.release_left)
    {
        count = slot.release_left;
    }
    return FVM_OK;
}


/* Observe bounded remaining output on the live conversion grid without consuming lookahead. */
extern "C" FVM_Result fvm_swf_sound_mixer_active_frames(const FVM_SWFSoundMixer *mixer, size_t maximum, size_t *out)
{
    if (!mixer || !out || !maximum || maximum > FVM_SWF_SOUND_MIXER_MAX_HORIZON)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t longest = 0;
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        size_t count = 0;
        const FVM_Result result = slot_horizon(mixer, mixer->slots[i], maximum, count);
        if (result != FVM_OK)
        {
            return result;
        }
        if (count > longest)
        {
            longest = count;
        }
        if (longest == maximum)
        {
            break;
        }
    }
    *out = longest;
    return FVM_OK;
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Result fvm_script_sound_mixer_stream_horizon(const FVM_SWFSoundMixer *mixer,
    unsigned long instance, size_t maximum, size_t *out)
{
    if (!mixer || !instance || !out || !maximum || maximum > FVM_SWF_SOUND_MIXER_MAX_HORIZON)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t longest = 0;
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        const FVM_SWFSoundMixerSlot &slot = mixer->slots[i];
        if (!slot.voice || !slot.streaming || slot.script_instance != instance)
        {
            continue;
        }
        size_t count = 0;
        const FVM_Result result = slot_horizon(mixer, slot, maximum, count);
        if (result != FVM_OK)
        {
            return result;
        }
        if (count > longest)
        {
            longest = count;
        }
    }
    *out = longest;
    return FVM_OK;
}

/* Copyright (c) 2026 bhgv
 * EN: Copy and extend native PCM for file and progressive Sound voices.
 * RU: Копирование и пополнение PCM для файловых и потоковых голосов Sound.
 */


/* EN: Copy external samples into one independently owned voice. The caller
 * supplies a validated counted PCM view through request. Honor the host byte
 * budget before allocating; no caller or VM pointer is retained.
 * RU: Скопировать внешний PCM в независимо владеющий голос. request содержит
 * проверенный буфер со счётчиком. Учесть лимит до выделения. Заимствованных
 * указателей вызывающей стороны и VM голос не сохраняет. */
static FVM_Result prepare_pcm(const FVM_ScriptSoundRequest &request, size_t budget, FVM_SWFSoundVoice **out)
{
    if (request.sound_id || !request.pcm_frames || !request.pcm_rate || request.stream_open > 1 ||
        (request.stream_open && (request.seconds != 0 || request.plays != 1 ||
            request.pcm_rate > FVM_SWF_SOUND_MIXER_MAX_RATE)) ||
        request.pcm_channels < FVM_SWF_SOUND_MONO_CHANNELS || request.pcm_channels > FVM_SWF_SOUND_STEREO_CHANNELS ||
        request.pcm_frames > (size_t)-1 / sizeof(short) / request.pcm_channels ||
        request.pcm_frames > ULONG_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double offset = request.seconds * request.pcm_rate;
    const size_t first = offset < request.pcm_frames ? static_cast<size_t>(offset) : request.pcm_frames;
    const size_t frames = request.pcm_frames - first;
    size_t bytes = 0;
    const FVM_Result result = voice_charge(frames, request.pcm_channels, 0, &bytes);
    if (result != FVM_OK || bytes > budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_SWFSoundVoice *voice = 0;
    try
    {
        voice = new FVM_SWFSoundVoice;
        voice->samples.resize(frames * request.pcm_channels);
        if (frames)
        {
            std::memcpy(voice->samples.begin(), request.pcm + first * request.pcm_channels,
                voice->samples.size() * sizeof(short));
        }
        voice->info.flags = FVM_SWF_SOUND_EVENT_LOOPS;
        voice->info.sample_rate = request.pcm_rate;
        voice->info.channels = request.pcm_channels;
        voice->info.source_first = static_cast<unsigned long>(first);
        voice->info.frames_per_play = frames;
        voice->info.play_count = request.plays;
        voice->info.finished = !frames;
        voice->script_instance = request.instance;
        voice->timeline = request.timeline_source != 0;
        voice->compact_pcm = voice->timeline || request.compact_pcm != 0;
        if (request.stream_open)
        {
            voice->stream_capacity = voice->samples.size();
            voice->stream_open = true;
        }
        fvm_script_sound_voice_set_profile(voice, &request);
        *out = voice;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        delete voice;
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See sound_voice_pcm.hpp. / См. sound_voice_pcm.hpp. */
bool fvm_script_sound_voice_stream_open(const FVM_SWFSoundVoice *voice)
{
    return voice->stream_open;
}


/* EN/RU: See sound_voice_pcm.hpp. / См. sound_voice_pcm.hpp. */
bool fvm_script_sound_voice_is_timeline(const FVM_SWFSoundVoice *voice)
{
    return voice->timeline;
}


/* EN/RU: See sound_voice_pcm.hpp. / См. sound_voice_pcm.hpp. */
FVM_Result fvm_script_sound_voice_append(FVM_SWFSoundVoice *voice, const FVM_ScriptSoundRequest &request,
    size_t budget)
{
    const unsigned int channels = voice->info.channels;
    if (!voice->stream_open || request.stream_open > 1 ||
        (request.pcm_frames && (!request.pcm || request.pcm_channels != channels ||
            request.pcm_rate != voice->info.sample_rate)) ||
        (!request.pcm_frames && request.stream_open))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (voice->compact_pcm && voice->info.frame_in_play)
    {
        /* Lookahead and interpolation phase already live in the mixer slot. */
        const size_t consumed = voice->info.frame_in_play;
        const size_t remaining = voice->info.frames_per_play - consumed;
        if (consumed > ULONG_MAX - voice->info.source_first)
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (remaining)
        {
            std::memmove(voice->samples.begin(), voice->samples.begin() + consumed * channels,
                remaining * channels * sizeof(short));
        }
        voice->samples.resize(remaining * channels);
        voice->info.frames_per_play = remaining;
        voice->info.frame_in_play = 0;
        voice->info.source_first += static_cast<unsigned long>(consumed);
    }
    const size_t existing = voice->samples.size();
    const size_t maximum = (size_t)-1 / sizeof(short);
    if (request.pcm_frames > (maximum - existing) / channels)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t required = existing + request.pcm_frames * channels;
    if (required > voice->stream_capacity)
    {
        const size_t extra = budget / sizeof(short);
        if (required - voice->stream_capacity > extra)
        {
            return FVM_OUT_OF_MEMORY;
        }
        const size_t limit = extra < maximum - voice->stream_capacity ? voice->stream_capacity + extra : maximum;
        const size_t doubled = voice->stream_capacity < limit - voice->stream_capacity ?
            voice->stream_capacity * 2 : limit;
        const size_t capacity = required < doubled ? doubled : required;
        try
        {
            voice->samples.reserve(capacity);
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OUT_OF_MEMORY;
        }
        voice->stream_capacity = capacity;
    }
    if (required != existing)
    {
        voice->samples.resize(required);
        std::memcpy(voice->samples.begin() + existing, request.pcm, (required - existing) * sizeof(short));
        voice->info.frames_per_play = required / channels;
    }
    voice->stream_open = request.stream_open != 0;
    voice->info.finished = !voice->stream_open && voice->info.frame_in_play == voice->info.frames_per_play;
    return FVM_OK;
}


/* EN: Read available raw frames from a private progressive voice. Leave its
 * cursor at the exhausted boundary for an upcoming append and write only the
 * returned number of values to out. The mixer validates the destination.
 * RU: Прочитать готовые кадры потокового голоса. Оставить позицию на границе
 * данных для следующего добавления. В out записать возвращённое число значений.
 * Микшер проверяет буфер назначения. */
static size_t read_progressive_pcm(FVM_SWFSoundVoice &voice, size_t frames, short *out)
{
    const size_t available = voice.info.frames_per_play - voice.info.frame_in_play;
    const size_t count = frames < available ? frames : available;
    const size_t values = count * voice.info.channels;
    if (values)
    {
        std::memcpy(out, voice.samples.begin() + voice.info.frame_in_play * voice.info.channels, values * sizeof(short));
        voice.info.frame_in_play += count;
    }
    voice.info.finished = !voice.stream_open && voice.info.frame_in_play == voice.info.frames_per_play;
    return values;
}

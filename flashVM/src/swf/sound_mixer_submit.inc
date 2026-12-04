/* Copyright (c) 2026 bhgv
 * EN: Accept native mixer voices after admission checks and owned preparation.
 * RU: Принятие нативных голосов после проверки условий и подготовки данных.
 */


/* Match SyncNoMultiple policy without consulting a source context or preparing a voice. */
extern "C" FVM_Result fvm_swf_sound_mixer_sound_active(const FVM_SWFSoundMixer *mixer, unsigned int id, int *out)
{
    if (!mixer || !out || !id || id > FVM_SWF_SOUND_ID_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    int active = 0;
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        if (mixer->slots[i].voice && !mixer->slots[i].release_frames && mixer->slots[i].sound_id == id)
        {
            active = 1;
            break;
        }
    }
    *out = active;
    return FVM_OK;
}


/* Adopt prepared independent ownership only after every fallible policy check has succeeded. */
extern "C" FVM_Result
fvm_swf_sound_mixer_submit_prepared_bounded(FVM_SWFSoundMixer *mixer, FVM_SWFSoundVoice **voice, size_t budget)
{
    if (!mixer || !voice || !*voice)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SWFSoundVoiceInfo progress;
    progress.struct_size = sizeof(progress);
    FVM_Result result = fvm_swf_sound_voice_info(*voice, &progress);
    if (result != FVM_OK)
    {
        return result;
    }
    if (progress.flags & FVM_SWF_SOUND_EVENT_NO_MULTIPLE)
    {
        for (size_t i = 0; i < mixer->slots.size(); ++i)
        {
            if (mixer->slots[i].voice && !mixer->slots[i].release_frames &&
                mixer->slots[i].sound_id == progress.sound_id)
            {
                fvm_swf_sound_voice_close(*voice);
                *voice = 0;
                return FVM_OK;
            }
        }
    }
    if (!(mixer->config.flags & FVM_SWF_SOUND_MIXER_CONVERT) &&
        (progress.sample_rate != mixer->info.sample_rate || progress.channels != mixer->info.channels))
    {
        return FVM_UNSUPPORTED;
    }
    if (progress.finished)
    {
        fvm_swf_sound_voice_close(*voice);
        *voice = 0;
        return FVM_OK;
    }
    FVM_SWFSoundMixerStorageInfo retained;
    FVM_SWFSoundVoiceStorageInfo incoming;
    retained.struct_size = sizeof(retained);
    incoming.struct_size = sizeof(incoming);
    result = fvm_swf_sound_mixer_storage_info(mixer, &retained);
    if (result == FVM_OK)
    {
        result = fvm_swf_sound_voice_storage_info(*voice, &incoming);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (retained.retained_bytes > budget || incoming.retained_bytes > budget - retained.retained_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        if (!mixer->slots[i].voice)
        {
            FVM_SWFSoundMixerSlot &slot = mixer->slots[i];
            slot.sound_id = progress.sound_id;
            slot.voice = *voice;
            fvm_script_sound_voice_dictionary(*voice, &slot.source, &slot.source_id);
            slot.script_instance = fvm_script_sound_voice_gains(*voice, slot.gains, &slot.clip_scope);
            slot.streaming = fvm_script_sound_voice_stream_open(*voice);
            slot.timeline = fvm_script_sound_voice_is_timeline(*voice);
            slot.held = false;
            slot.source_rate = progress.sample_rate;
            slot.source_channels = progress.channels;
            slot.phase = 0;
            slot.release_frames = slot.release_left = 0;
            slot.ready = slot.left_valid = slot.right_valid = false;
            slot.converted =
                progress.sample_rate != mixer->info.sample_rate || progress.channels != mixer->info.channels;
            ++mixer->info.active_voices;
            *voice = 0;
            return FVM_OK;
        }
    }
    return FVM_OUT_OF_MEMORY;
}


/* Preserve the existing adoption ABI with no additional host-wide storage ceiling. */
extern "C" FVM_Result fvm_swf_sound_mixer_submit_prepared(FVM_SWFSoundMixer *mixer, FVM_SWFSoundVoice **voice)
{
    return fvm_swf_sound_mixer_submit_prepared_bounded(mixer, voice, (size_t)-1);
}


/* Resolve control identity before changing slots; a failed snapshot never interrupts old voices. */
extern "C" FVM_Result fvm_swf_sound_mixer_submit(FVM_SWFSoundMixer *mixer, FVM_Context *context, size_t ordinal)
{
    if (!mixer)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SWFSoundEvent event;
    event.struct_size = sizeof(event);
    FVM_Result result = fvm_swf_sound_event_at(context, ordinal, &event);
    if (result != FVM_OK)
    {
        return result;
    }
    /* A stop is meaningful even if its source codec/rate cannot be rendered by this mixer. */
    if (event.flags & FVM_SWF_SOUND_EVENT_STOP)
    {
        return fvm_swf_sound_mixer_stop_id(mixer, event.sound_id);
    }
    if (event.flags & FVM_SWF_SOUND_EVENT_NO_MULTIPLE)
    {
        for (size_t i = 0; i < mixer->slots.size(); ++i)
        {
            if (mixer->slots[i].voice && !mixer->slots[i].release_frames && mixer->slots[i].sound_id == event.sound_id)
            {
                return FVM_OK;
            }
        }
    }
    FVM_SWFSoundInfo source;
    source.struct_size = sizeof(source);
    result = fvm_swf_sound_info(context, event.sound_id, &source);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!(mixer->config.flags & FVM_SWF_SOUND_MIXER_CONVERT) &&
        (source.sample_rate != mixer->info.sample_rate || source.channels != mixer->info.channels))
    {
        return FVM_UNSUPPORTED;
    }
    /* Prepare before publication. Empty/zero-loop events consume no voice slot, even when full. */
    FVM_SWFSoundVoice *voice = 0;
    result = fvm_swf_sound_voice_open(context, ordinal, &voice);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_swf_sound_mixer_submit_prepared(mixer, &voice);
    fvm_swf_sound_voice_close(voice); /* Failure leaves the temporary owner with this caller. */
    return result;
}

/* Copyright (c) 2026 bhgv
 * EN: Submit child PCM and reconcile its owner-thread timeline with the native producer.
 * RU: Передача дочернего PCM и сверка шкалы владельца с нативным производителем.
 */


/* [GC:] EN: Borrow the existing slot or a free owner slot for a new clip.
 * RU: Получить слот клипа либо свободный слот владельца для нового клипа. */
static FVM_DesktopChildStream *child_slot(FVM_DesktopAudio *audio, FVM_Object *clip)
{
    FVM_DesktopChildStream *free_slot = 0;
    size_t i;
    for (i = 0; i < FVM_DESKTOP_AUDIO_VOICES; ++i)
    {
        FVM_DesktopChildStream *slot = &audio->child_streams[i];
        if (slot->clip == clip)
        {
            return slot;
        }
        if (!slot->clip && !free_slot)
        {
            free_slot = slot;
        }
    }
    return free_slot;
}


/* [GC:] EN: Adopt one entered-frame block, preserving resampling phase across contiguous samples.
 * RU: Принять блок вошедшего кадра с сохранением фазы передискретизации соседних сэмплов. */
static FVM_Result child_stream(FVM_Context *context, FVM_Object *clip, FVM_ScriptSoundRequest *request,
    FVM_DesktopAudio *audio)
{
    FVM_Object *root = fvm_clip_sound_root(clip);
    FVM_DesktopChildStream *slot;
    FVM_MovieClipPlaybackInfo playback;
    FVM_SWFSoundVoice *voice = 0;
    unsigned long navigation = 0;
    size_t remaining = 0, skip, discard;
    int continuing, fresh, started, has_preroll;
    FVM_Result result = FVM_OK;
    if (!audio->device)
    {
        result = open_deferred_audio(context, root, audio);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (!audio->mixer)
    {
        return FVM_UNSUPPORTED;
    }
    playback.struct_size = sizeof(playback);
    result = fvm_movieclip_get_playback_info(context, clip, &playback);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_get_navigation(context, clip, &navigation);
    }
    if (result == FVM_OK)
    {
        result = sync_timeline(context, root, audio, 0);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    slot = child_slot(audio, clip);
    if (!slot)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fresh = !slot->clip;
    if (fresh)
    {
        result = fvm_gc_pin(context, clip);
        if (result != FVM_OK)
        {
            return result;
        }
        audio->child_owner = context;
        slot->clip = clip;
        slot->instance = request->instance;
    }
    continuing = !fresh && slot->open && slot->source == request->timeline_source &&
        slot->navigation == navigation && slot->epoch == audio->child_epoch && slot->frame == request->timeline_previous_frame;
    skip = continuing ? slot->skip : request->timeline_seek_skip;
    started = continuing && slot->started;
    discard = skip < request->pcm_frames ? skip : request->pcm_frames;
    if (discard)
    {
        request->pcm += discard * request->pcm_channels;
        request->pcm_frames -= discard;
        skip -= discard;
    }
    if (SDL_LockMutex(audio->mutex) != 0)
    {
        return FVM_ERROR;
    }
    audio->child_held = 1;
    if (!continuing)
    {
        fvm_script_sound_mixer_timeline_discard(audio->mixer, request->instance);
    }
    result = event_remaining(audio, &remaining);
    if (result == FVM_OK && started && (request->pcm_frames || !request->stream_open))
    {
        request->operation = FVM_SCRIPT_SOUND_APPEND;
        result = fvm_script_sound_mixer_append(audio->mixer, request, remaining);
        if (result == FVM_NOT_FOUND)
        {
            result = FVM_OK; /* An explicit sound stop suppresses the rest of this contiguous run. */
        }
    }
    SDL_UnlockMutex(audio->mutex);
    has_preroll = !continuing && request->timeline_seek_frame;
    if (result == FVM_OK && !started && (request->pcm_frames || has_preroll))
    {
        request->operation = FVM_SCRIPT_SOUND_START;
        result = has_preroll ?
            fvm_clip_pcm_seek_voice(context, clip, playback.frame, request, remaining, &voice) :
            fvm_script_sound_open(context, request, remaining, &voice);
        if (result == FVM_OK)
        {
            if (SDL_LockMutex(audio->mutex) != 0)
            {
                result = FVM_ERROR;
            }
            else
            {
                result = submit_event_voice(audio, &voice);
                started = result == FVM_OK;
                SDL_UnlockMutex(audio->mutex);
            }
        }
        fvm_swf_sound_voice_close(voice);
    }
    if (result == FVM_OK)
    {
        slot->source = request->timeline_source;
        slot->navigation = navigation;
        slot->epoch = audio->child_epoch;
        slot->frame = playback.frame;
        slot->skip = skip;
        slot->started = started;
        slot->open = request->stream_open != 0;
        ++audio->events;
    }
    return result;
}


/* [GC:] EN: Observe owner clips outside the mixer lock and publish holds and removals together.
 * RU: Проверить клипы владельца вне блокировки микшера и вместе применить паузы и удаления. */
static FVM_Result child_stream_sync(FVM_Context *context, FVM_Object *root, FVM_DesktopAudio *audio)
{
    int remove[FVM_DESKTOP_AUDIO_VOICES] = {0};
    int hold[FVM_DESKTOP_AUDIO_VOICES] = {0};
    size_t i;
    if (!audio->child_owner)
    {
        return FVM_OK;
    }
    for (i = 0; i < FVM_DESKTOP_AUDIO_VOICES; ++i)
    {
        const FVM_DesktopChildStream *slot = &audio->child_streams[i];
        if (slot->clip)
        {
            unsigned long source = 0, navigation = 0;
            int attached = 0;
            FVM_MovieClipPlaybackInfo playback;
            FVM_Result result = root ? fvm_movieclip_stage_attached(context, slot->clip, root, &attached) : FVM_OK;
            if (result == FVM_OK && attached)
            {
                result = fvm_clip_pcm_stream_id(context, slot->clip, &source);
            }
            if (result == FVM_OK && attached && source == slot->source)
            {
                result = fvm_movieclip_get_navigation(context, slot->clip, &navigation);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            if (!attached || source != slot->source || navigation != slot->navigation)
            {
                remove[i] = 1;
                continue;
            }
            playback.struct_size = sizeof(playback);
            result = fvm_movieclip_get_playback_info(context, slot->clip, &playback);
            if (result != FVM_OK)
            {
                return result;
            }
            hold[i] = !playback.playing || !playback.entered;
        }
    }
    if (SDL_LockMutex(audio->mutex) != 0)
    {
        return FVM_ERROR;
    }
    for (i = 0; i < FVM_DESKTOP_AUDIO_VOICES; ++i)
    {
        const FVM_DesktopChildStream *slot = &audio->child_streams[i];
        if (slot->clip)
        {
            if (remove[i])
            {
                fvm_script_sound_mixer_timeline_discard(audio->mixer, slot->instance);
            }
            else if (!slot->open && !fvm_script_sound_mixer_timeline_active(audio->mixer, slot->instance))
            {
                remove[i] = 1;
            }
            else
            {
                fvm_script_sound_mixer_timeline_hold(audio->mixer, slot->instance, hold[i]);
            }
        }
    }
    audio->child_held = 0;
    SDL_UnlockMutex(audio->mutex);
    for (i = 0; i < FVM_DESKTOP_AUDIO_VOICES; ++i)
    {
        if (remove[i])
        {
            fvm_gc_unpin(context, audio->child_streams[i].clip);
            memset(&audio->child_streams[i], 0, sizeof(audio->child_streams[i]));
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Release remaining owner pins after the worker has stopped.
 * RU: Освободить удержания владельца после остановки рабочего потока. */
static void child_stream_close(FVM_DesktopAudio *audio)
{
    size_t i;
    for (i = 0; i < FVM_DESKTOP_AUDIO_VOICES; ++i)
    {
        if (audio->child_streams[i].clip)
        {
            fvm_gc_unpin(audio->child_owner, audio->child_streams[i].clip);
        }
    }
}

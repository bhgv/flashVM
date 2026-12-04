/* Copyright (c) 2026 bhgv
 * EN: Track the native queue endpoints of latest AVM1 playback tickets.
 * RU: Отслеживать границы очереди последних запусков AVM1.
 */


/* EN: Cancel matching tickets under the worker mutex. A nonzero ID selects its source dictionary.
 * RU: Отменить совпавшие билеты под мьютексом. Ненулевой ID выбирает словарь своего источника. */
static void cancel_completions(FVM_DesktopAudio *audio, unsigned long instance, unsigned long scope,
    unsigned long source, unsigned int id)
{
    size_t i;
    for (i = 0; i < FVM_DESKTOP_AUDIO_COMPLETIONS; ++i)
    {
        FVM_DesktopSoundCompletion *entry = &audio->completions[i];
        if ((!instance || entry->instance == instance) && (!scope || entry->scope == scope) &&
            (!id || (entry->source == source && entry->sound_id == id)))
        {
            entry->instance = 0;
        }
    }
}


/* EN: Observe one epoch's played cursor and next composition position under mutex.
 * RU: Прочитать позицию проигрывания и следующую позицию смешивания под мьютексом. */
static FVM_Result completion_clock(FVM_DesktopAudio *audio, double *played, double *cursor)
{
    FVM_Result result;
    if (audio->composition)
    {
        FVM_SWFSoundMixQueueClock clock;
        FVM_SWFSoundMixQueuePending pending;
        clock.struct_size = sizeof(clock);
        pending.struct_size = sizeof(pending);
        result = fvm_swf_sound_mix_queue_clock_info(audio->composition, &clock);
        if (result == FVM_OK)
        {
            result = fvm_swf_sound_mix_queue_pending(audio->composition, &pending);
        }
        if (result == FVM_OK)
        {
            *played = clock.played_frames;
            *cursor = clock.submitted_frames + pending.frames;
        }
    }
    else
    {
        FVM_SWFSoundOutputInfo info;
        info.struct_size = sizeof(info);
        result = fvm_swf_sound_output_info(audio->output, &info);
        if (result == FVM_OK)
        {
            *played = info.played_frames;
            *cursor = info.submitted_frames + info.pending_frames;
        }
    }
    return result;
}


/* EN: Match an instance before filling any earlier vacancy in the fixed table.
 * RU: Найти экземпляр перед повторным использованием свободной ячейки. */
static FVM_DesktopSoundCompletion *completion_slot(FVM_DesktopAudio *audio, unsigned long instance, int reserve)
{
    FVM_DesktopSoundCompletion *vacancy = NULL;
    size_t i;
    for (i = 0; i < FVM_DESKTOP_AUDIO_COMPLETIONS; ++i)
    {
        FVM_DesktopSoundCompletion *entry = &audio->completions[i];
        if (entry->instance == instance)
        {
            return entry;
        }
        if (!entry->instance && !vacancy)
        {
            vacancy = entry;
        }
    }
    return reserve ? vacancy : NULL;
}


/* EN: Publish a deadline only after actual voice ownership transfer succeeds.
 * A zero ticket submits an untracked voice.
 * RU: Опубликовать границу только после успешной передачи голоса.
 * Нулевой билет передаёт голос без отслеживания завершения. */
static FVM_Result submit_linked_voice(FVM_DesktopAudio *audio, FVM_SWFSoundVoice **voice,
    FVM_ScriptSoundRequest *request)
{
    FVM_DesktopSoundCompletion *slot;
    double duration, played, cursor;
    FVM_Result result = fvm_swf_sound_voice_output_frames(*voice, FVM_DESKTOP_AUDIO_RATE, &duration);
    if (result != FVM_OK || !duration || !request->ticket)
    {
        return result == FVM_OK ? submit_event_voice(audio, voice) : result;
    }
    slot = completion_slot(audio, request->instance, 1);
    if (!slot)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = completion_clock(audio, &played, &cursor);
    if (result == FVM_OK)
    {
        result = submit_event_voice(audio, voice);
    }
    if (result == FVM_OK)
    {
        slot->instance = request->instance;
        slot->ticket = request->ticket;
        slot->scope = request->scope;
        slot->source = request->source;
        slot->sound_id = request->sound_id;
        slot->end_frame = cursor + duration;
        slot->streaming = request->stream_open != 0;
        request->outcome = FVM_SCRIPT_SOUND_PENDING;
    }
    return result;
}


/* EN: Consume one matching natural completion after the device dequeues all its PCM.
 * RU: Принять однократное естественное завершение после выдачи всех его PCM. */
static FVM_Result poll_completion(FVM_DesktopAudio *audio, FVM_ScriptSoundRequest *request)
{
    FVM_DesktopSoundCompletion *slot = completion_slot(audio, request->instance, 0);
    double played, cursor;
    FVM_Result result;
    if (!slot || slot->ticket != request->ticket)
    {
        return FVM_OK;
    }
    if (slot->streaming && fvm_script_sound_mixer_stream_active(audio->mixer, request->instance))
    {
        request->outcome = FVM_SCRIPT_SOUND_PENDING;
        return FVM_OK;
    }
    result = completion_clock(audio, &played, &cursor);
    if (result == FVM_OK)
    {
        if (slot->streaming)
        {
            slot->end_frame = cursor; /* The retired voice's final PCM is already mixed. */
            slot->streaming = 0;
        }
        request->outcome = FVM_SCRIPT_SOUND_PENDING;
        if (played >= slot->end_frame)
        {
            request->outcome = FVM_SCRIPT_SOUND_COMPLETE;
            slot->instance = 0;
        }
    }
    return result;
}

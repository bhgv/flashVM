/* Copyright (c) 2026 bhgv
 * EN: Route linked native voices and track acknowledged FIFO completion.
 * RU: Маршрутизация связанных нативных голосов и завершение по подтверждённой FIFO.
 */
#include "player_audio_script.h"
#include "flashvm/multimedia.h"
#include "flashvm/swf_sound_output.h"
#include <string.h>

/* EN/RU: See player_audio_script.h. / См. player_audio_script.h. */
void fvm_paired_audio_reset_clock(FVM_PairedAudio *audio)
{
    audio->mixed_frames = audio->submitted_frames = audio->dequeued_frames = 0;
    memset(audio->tickets, 0, sizeof(audio->tickets));
}


/* EN/RU: See player_audio_script.h. / См. player_audio_script.h. */
void fvm_paired_audio_cancel_tickets(FVM_PairedAudio *audio, unsigned long instance,
    unsigned long scope, unsigned long source, unsigned id)
{
    size_t i;
    for (i = 0; i < FVM_PAIRED_AUDIO_TICKETS; ++i)
    {
        FVM_PairedAudioTicket *entry = &audio->tickets[i];
        if ((!instance || entry->instance == instance) && (!scope || entry->scope == scope) &&
            (!source || entry->source == source) &&
            (!id || (entry->source == source && entry->sound_id == id)))
        {
            entry->instance = 0;
        }
    }
}


/* EN: Find the latest ticket for this instance before reusing a vacant slot.
 * RU: Найти последний билет экземпляра до повторного использования пустой ячейки. */
static FVM_PairedAudioTicket *slot_for(FVM_PairedAudio *audio, unsigned long instance, int reserve)
{
    FVM_PairedAudioTicket *vacancy = NULL;
    size_t i;
    for (i = 0; i < FVM_PAIRED_AUDIO_TICKETS; ++i)
    {
        FVM_PairedAudioTicket *entry = &audio->tickets[i];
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


/* EN/RU: See player_audio_script.h. / См. player_audio_script.h. */
FVM_Result fvm_paired_audio_track_streams(FVM_PairedAudio *audio, size_t frames)
{
    size_t i;
    for (i = 0; i < FVM_PAIRED_AUDIO_TICKETS; ++i)
    {
        FVM_PairedAudioTicket *entry = &audio->tickets[i];
        if (entry->instance && entry->streaming)
        {
            size_t count = 0;
            FVM_Result result = fvm_script_sound_mixer_stream_horizon(audio->mixer,
                entry->instance, frames, &count);
            if (result != FVM_OK)
            {
                return result;
            }
            if (count)
            {
                entry->end_frame = audio->mixed_frames + (double)count;
            }
        }
    }
    return FVM_OK;
}


/* EN: Prepare PCM and commit the ticket only with successful voice transfer.
 * RU: Подготовить PCM и принять билет только при успешной передаче голоса. */
static FVM_Result start(FVM_Context *context, FVM_PairedAudio *audio, FVM_ScriptSoundRequest *request)
{
    FVM_SWFSoundMixerStorageInfo storage;
    FVM_ScriptSoundRequest prepared = *request;
    FVM_SWFSoundVoice *voice = NULL;
    FVM_PairedAudioTicket *slot = NULL;
    double duration = 0;
    FVM_Result result;
    if (request->stream_open)
    {
        /* EN: APPEND selects a single open voice by instance. Producers stop
         * a previous stream before opening another. Compact consumed PCM.
         * RU: APPEND выбирает один открытый голос по instance. Производитель
         * останавливает прежний поток перед новым. Удалять использованный PCM. */
        if (fvm_script_sound_mixer_stream_active(audio->mixer, request->instance))
        {
            return FVM_INVALID_ARGUMENT;
        }
        prepared.compact_pcm = 1;
    }
    storage.struct_size = sizeof(storage);
    result = fvm_swf_sound_mixer_storage_info(audio->mixer, &storage);
    if (result == FVM_OK)
    {
        result = storage.retained_bytes <= FVM_PAIRED_AUDIO_BUDGET ?
            fvm_script_sound_open(context, &prepared, FVM_PAIRED_AUDIO_BUDGET - storage.retained_bytes, &voice) :
            FVM_OUT_OF_MEMORY;
    }
    if (result == FVM_OK && !request->stream_open)
    {
        result = fvm_swf_sound_voice_output_frames(voice, audio->source.rate, &duration);
    }
    if (result == FVM_OK && request->ticket && (duration || request->stream_open))
    {
        slot = slot_for(audio, request->instance, 1);
        if (!slot)
        {
            result = FVM_OUT_OF_MEMORY;
        }
        else if (audio->mixed_frames > FVM_SWF_SOUND_OUTPUT_MAX_CLOCK - duration)
        {
            result = FVM_UNSUPPORTED;
        }
    }
    if (result == FVM_OK)
    {
        result = fvm_swf_sound_mixer_submit_prepared_bounded(audio->mixer, &voice, FVM_PAIRED_AUDIO_BUDGET);
        if (result == FVM_OK && slot)
        {
            slot->instance = request->instance;
            slot->ticket = request->ticket;
            slot->scope = request->scope;
            slot->source = request->source;
            slot->sound_id = request->sound_id;
            slot->streaming = request->stream_open != 0;
            slot->end_frame = slot->streaming ? audio->dequeued_frames : audio->mixed_frames + duration;
            request->outcome = FVM_SCRIPT_SOUND_PENDING;
        }
        else if (result == FVM_OK && request->ticket)
        {
            /* EN: A zero-length restart supersedes an older completion.
             * RU: Пустой перезапуск заменяет прежнее завершение. */
            fvm_paired_audio_cancel_tickets(audio, request->instance, 0, 0, 0);
        }
    }
    fvm_swf_sound_voice_close(voice);
    return result;
}


/* EN/RU: See player_audio_script.h. / См. player_audio_script.h. */
FVM_Result fvm_paired_audio_script(FVM_Context *context, FVM_Object *clip,
    FVM_ScriptSoundRequest *request, void *state)
{
    FVM_PairedAudio *audio = state;
    FVM_Result result;
    (void)clip;
    if (audio->unavailable)
    {
        return request->operation == FVM_SCRIPT_SOUND_APPEND ? FVM_NOT_FOUND : FVM_OK;
    }
    if (request->operation == FVM_SCRIPT_SOUND_START)
    {
        return start(context, audio, request);
    }
    if (request->operation == FVM_SCRIPT_SOUND_POLL)
    {
        FVM_PairedAudioTicket *slot = request->instance ? slot_for(audio, request->instance, 0) : NULL;
        if (slot && slot->ticket == request->ticket)
        {
            request->outcome = FVM_SCRIPT_SOUND_PENDING;
            if ((!slot->streaming || !fvm_script_sound_mixer_stream_active(audio->mixer, slot->instance)) &&
                audio->dequeued_frames >= slot->end_frame)
            {
                request->outcome = FVM_SCRIPT_SOUND_COMPLETE;
                slot->instance = 0;
            }
        }
        return FVM_OK;
    }
    if (request->operation == FVM_SCRIPT_SOUND_TIMELINE)
    {
        return FVM_OK; /* Deferred: separate authored timeline stream clock. */
    }
    if (request->operation == FVM_SCRIPT_SOUND_APPEND)
    {
        FVM_SWFSoundMixerStorageInfo storage;
        storage.struct_size = sizeof(storage);
        result = fvm_swf_sound_mixer_storage_info(audio->mixer, &storage);
        if (result != FVM_OK)
        {
            return result;
        }
        return storage.retained_bytes <= FVM_PAIRED_AUDIO_BUDGET ?
            fvm_script_sound_mixer_append(audio->mixer, request, FVM_PAIRED_AUDIO_BUDGET - storage.retained_bytes) :
            FVM_OUT_OF_MEMORY;
    }
    if (request->operation != FVM_SCRIPT_SOUND_STOP)
    {
        return fvm_script_sound_mixer_control(audio->mixer, request);
    }
    if (!request->sound_id && !request->instance && !request->scope && !request->source)
    {
        return fvm_audio_stop_all(context);
    }
    result = !request->instance && !request->scope && !request->source ?
        fvm_swf_sound_mixer_stop_id(audio->mixer, request->sound_id) :
        fvm_script_sound_mixer_control(audio->mixer, request);
    if (result == FVM_OK)
    {
        fvm_paired_audio_cancel_tickets(audio, request->instance, request->scope,
            request->source, request->sound_id);
    }
    return result;
}

/* Copyright (c) 2026 bhgv
 * EN: Owner-only root/child timeline PCM, continuity, holds and clip lifetimes.
 * RU: PCM корневой/дочерней шкалы у владельца, непрерывность, паузы и жизнь клипов.
 */
#include "player_audio_script.h"
#include "flashvm/gc.h"
#include "flashvm/movieclip.h"
#include <string.h>


/* [GC:] EN: Find clip's pinned generation slot or an unused slot in audio.
 * RU: Найти закреплённый слот клипа текущего поколения audio либо пустой слот. */
static FVM_PairedChildStream *child_slot(FVM_PairedAudio *audio, FVM_Object *clip)
{
    size_t i;
    FVM_PairedChildStream *vacancy = NULL;
    for (i = 0; i < FVM_SWF_SOUND_MIXER_MAX_VOICES; ++i)
    {
        FVM_PairedChildStream *slot = &audio->children[i];
        if (slot->clip == clip)
        {
            return slot;
        }
        if (!slot->clip && !vacancy)
        {
            vacancy = slot;
        }
    }
    return vacancy;
}


/* EN: Return remaining shared retained mixer budget, including all other voices.
 * RU: Вернуть остаток общего лимита удерживаемой памяти всех голосов. */
static FVM_Result budget(FVM_PairedAudio *audio, size_t *remaining)
{
    FVM_SWFSoundMixerStorageInfo storage;
    FVM_Result result;
    storage.struct_size = sizeof(storage);
    result = fvm_swf_sound_mixer_storage_info(audio->mixer, &storage);
    if (result != FVM_OK)
    {
        return result;
    }
    if (storage.retained_bytes > FVM_PAIRED_AUDIO_BUDGET)
    {
        return FVM_OUT_OF_MEMORY;
    }
    *remaining = FVM_PAIRED_AUDIO_BUDGET - storage.retained_bytes;
    return FVM_OK;
}


/* [GC:] EN/RU: See player_audio_script.h. / См. player_audio_script.h. */
FVM_Result fvm_paired_audio_child(FVM_Context *context, FVM_Object *clip,
    FVM_ScriptSoundRequest *request, FVM_PairedAudio *audio)
{
    FVM_MovieClipPlaybackInfo playback;
    FVM_PairedChildStream *slot;
    FVM_ScriptSoundRequest prepared = *request;
    FVM_SWFSoundVoice *voice = NULL;
    unsigned long navigation = 0;
    size_t remaining = 0, skip, discard;
    int fresh, continuing, started, preroll;
    FVM_Result result;
    playback.struct_size = sizeof(playback);
    result = fvm_movieclip_get_playback_info(context, clip, &playback);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_get_navigation(context, clip, &navigation);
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
    }
    continuing = !fresh && slot->open && slot->instance == request->instance &&
        slot->source == request->timeline_source &&
        slot->navigation == navigation && slot->frame == request->timeline_previous_frame;
    skip = continuing ? slot->skip : request->timeline_seek_skip;
    started = continuing && slot->started;
    discard = skip < prepared.pcm_frames ? skip : prepared.pcm_frames;
    if (discard)
    {
        prepared.pcm += discard * prepared.pcm_channels;
        prepared.pcm_frames -= discard;
        skip -= discard;
    }
    if (!continuing)
    {
        if (!fresh && slot->instance != request->instance)
        {
            fvm_script_sound_mixer_timeline_discard(audio->mixer, slot->instance);
        }
        fvm_script_sound_mixer_timeline_discard(audio->mixer, request->instance);
    }
    result = budget(audio, &remaining);
    if (result == FVM_OK && started && (prepared.pcm_frames || !prepared.stream_open))
    {
        prepared.operation = FVM_SCRIPT_SOUND_APPEND;
        result = fvm_script_sound_mixer_append(audio->mixer, &prepared, remaining);
        if (result == FVM_NOT_FOUND)
        {
            /* EN: StopSounds suppresses remaining blocks in the contiguous run.
             * RU: StopSounds подавляет остаток блоков непрерывного участка. */
            result = FVM_OK;
        }
    }
    preroll = !continuing && prepared.timeline_seek_frame;
    if (result == FVM_OK && !started && (prepared.pcm_frames || preroll))
    {
        prepared.operation = FVM_SCRIPT_SOUND_START;
        result = preroll ? fvm_clip_pcm_seek_voice(context, clip, playback.frame, &prepared, remaining, &voice) :
            fvm_script_sound_open(context, &prepared, remaining, &voice);
        if (result == FVM_OK)
        {
            result = fvm_swf_sound_mixer_submit_prepared_bounded(audio->mixer, &voice, FVM_PAIRED_AUDIO_BUDGET);
            started = result == FVM_OK;
        }
        fvm_swf_sound_voice_close(voice);
    }
    if (result == FVM_OK)
    {
        slot->clip = clip;
        slot->instance = request->instance;
        slot->source = request->timeline_source;
        slot->navigation = navigation;
        slot->frame = playback.frame;
        slot->skip = skip;
        slot->started = started;
        slot->open = request->stream_open != 0;
    }
    else if (fresh)
    {
        fvm_gc_unpin(context, clip);
    }
    return result;
}


/* [GC:] EN/RU: See player_audio_script.h. / См. player_audio_script.h. */
FVM_Result fvm_paired_audio_child_sync(FVM_Context *context, FVM_Object *root, FVM_PairedAudio *audio)
{
    size_t i;
    for (i = 0; i < FVM_SWF_SOUND_MIXER_MAX_VOICES; ++i)
    {
        FVM_PairedChildStream *slot = &audio->children[i];
        unsigned long source = 0, navigation = 0;
        int attached = 0;
        FVM_MovieClipPlaybackInfo playback;
        FVM_Result result;
        if (!slot->clip)
        {
            continue;
        }
        result = fvm_movieclip_stage_attached(context, slot->clip, root, &attached);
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
        if (!attached || source != slot->source || navigation != slot->navigation ||
            (!slot->open && !fvm_script_sound_mixer_timeline_active(audio->mixer, slot->instance)))
        {
            fvm_script_sound_mixer_timeline_discard(audio->mixer, slot->instance);
            result = fvm_gc_unpin(context, slot->clip);
            if (result != FVM_OK)
            {
                return result;
            }
            memset(slot, 0, sizeof(*slot));
            continue;
        }
        playback.struct_size = sizeof(playback);
        result = fvm_movieclip_get_playback_info(context, slot->clip, &playback);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_script_sound_mixer_timeline_hold(audio->mixer, slot->instance, !playback.playing || !playback.entered);
    }
    return FVM_OK;
}

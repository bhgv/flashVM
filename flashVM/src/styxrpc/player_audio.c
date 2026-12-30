/* Copyright (c) 2026 bhgv
 * EN: Bounded mixer and one acknowledged asynchronous PCM operation per owner turn.
 * RU: Ограниченный микшер и одна подтверждаемая асинхронная PCM-операция за такт.
 */
#include "player_audio.h"
#include "player_media_args.h"
#include "playback_internal.h"
#include "flashvm/audio_stop.h"
#include "flashvm/movieclip.h"
#include "../swf/script_sound.h"
#include <stdio.h>
#include <string.h>

#define AUDIO_BUDGET (32UL * 1024UL * 1024UL)
#define AUDIO_POLL_MS 10
#define AUDIO_AHEAD_DIVISOR 20U /* At most 50 ms in the remote software FIFO. */

/* EN/RU: See player_audio.h. / См. player_audio.h. */
int fvm_paired_audio_parse(FVM_PairedAudioSource *source, char *const *args)
{
    FVM_PairedAudioSource parsed;
    parsed.path = args[0];
    parsed.rate = fvm_media_decimal(args[1], 192000U);
    parsed.channels = fvm_media_decimal(args[2], 2U);
    if (!fvm_media_path(parsed.path) || parsed.rate < 8000U || !parsed.channels)
    {
        return 0;
    }
    *source = parsed;
    return 1;
}


/* EN: Drop local output immediately and serialize remote CLEAR after any SEND.
 * RU: Немедленно сбросить локальный вывод и поставить CLEAR после любого SEND. */
static FVM_Result stop_all(void *state)
{
    FVM_PairedAudio *audio = state;
    audio->pending_frames = 0;
    audio->clear_requested = audio->worker && !audio->retiring;
    return audio->mixer ? fvm_swf_sound_mixer_stop_all(audio->mixer) : FVM_OK;
}


/* EN: Device failure is sticky for this movie; never implicitly open a host device.
 * RU: Отказ устройства фиксируется для фильма; не открывать устройство хоста. */
static void fail(FVM_PairedAudio *audio, FVM_Result result)
{
    if (!audio->unavailable)
    {
        fprintf(stderr, "flashvm_styx_player: DisVM audio queue unavailable (%d)\n", (int)result);
    }
    audio->unavailable = 1;
    stop_all(audio);
    fvm_paired_audio_cancel(audio);
}


/* EN: Decode the entered event into native storage; preserve source and clip routing.
 * RU: Декодировать событие кадра в нативную память с учётом источника и клипа. */
static FVM_Result sound_event(FVM_Context *context, FVM_Object *clip, size_t ordinal, void *state)
{
    FVM_PairedAudio *audio = state;
    FVM_SWFSoundEvent event;
    FVM_ScriptSoundRequest profile;
    FVM_SWFSoundMixerStorageInfo storage;
    FVM_SWFSoundVoice *voice = NULL;
    FVM_Result result;
    int active = 0;
    if (audio->unavailable)
    {
        return FVM_OK;
    }
    event.struct_size = sizeof(event);
    result = fvm_swf_sound_event_at(context, ordinal, &event);
    memset(&profile, 0, sizeof(profile));
    if (result == FVM_OK)
    {
        result = fvm_clip_sound_profile(context, clip, &profile);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (event.flags & FVM_SWF_SOUND_EVENT_STOP)
    {
        if (profile.source)
        {
            profile.operation = FVM_SCRIPT_SOUND_STOP;
            profile.sound_id = event.sound_id;
            profile.scope = 0;
            return fvm_script_sound_mixer_control(audio->mixer, &profile);
        }
        return fvm_swf_sound_mixer_stop_id(audio->mixer, event.sound_id);
    }
    if (event.flags & FVM_SWF_SOUND_EVENT_NO_MULTIPLE)
    {
        if (profile.source)
        {
            active = fvm_script_sound_mixer_source_active(audio->mixer, profile.source, event.sound_id);
        }
        else
        {
            result = fvm_swf_sound_mixer_sound_active(audio->mixer, event.sound_id, &active);
        }
        if (active || result != FVM_OK)
        {
            return result;
        }
    }
    storage.struct_size = sizeof(storage);
    result = fvm_swf_sound_mixer_storage_info(audio->mixer, &storage);
    if (result == FVM_OK)
    {
        result = fvm_swf_sound_voice_open_bounded(context, ordinal, AUDIO_BUDGET - storage.retained_bytes, &voice);
    }
    if (result == FVM_OK)
    {
        fvm_script_sound_voice_set_profile(voice, &profile);
        result = fvm_swf_sound_mixer_submit_prepared_bounded(audio->mixer, &voice, AUDIO_BUDGET);
    }
    fvm_swf_sound_voice_close(voice);
    return result;
}


/* EN: Install only after a movie has committed, before the next timeline tick.
 * A rejected candidate must never clear the currently audible movie.
 * RU: Установить после принятия фильма, до следующего такта шкалы.
 * Отклонённый кандидат не должен сбрасывать текущий звук. */
static FVM_Result activate(FVM_PairedAudio *audio, FVM_StyxRpcPlayback *playback)
{
    FVM_SWFSoundMixerConfig config;
    FVM_AudioStopBinding *binding = NULL;
    FVM_Result result;
    fvm_paired_audio_cancel(audio);
    fvm_swf_sound_mixer_close(audio->mixer);
    audio->mixer = NULL;
    audio->epoch = playback->scene_epoch;
    audio->unavailable = 0;
    if (!playback->context)
    {
        return FVM_OK;
    }
    config.struct_size = sizeof(config);
    config.sample_rate = audio->source.rate;
    config.channels = audio->source.channels;
    config.voice_capacity = FVM_SWF_SOUND_MIXER_MAX_VOICES;
    config.flags = FVM_SWF_SOUND_MIXER_CONVERT;
    result = fvm_swf_sound_mixer_create_bounded(&config, AUDIO_BUDGET, &audio->mixer);
    if (result == FVM_OK)
    {
        fvm_script_sound_init_master(playback->context, audio->mixer);
        result = fvm_audio_stop_binding_create(playback->context, stop_all, audio, &binding);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_set_sound_callback(playback->context, sound_event, audio);
    }
    if (result != FVM_OK)
    {
        fvm_audio_stop_binding_close(binding);
    }
    return result;
}


/* EN: Shorten sleep only while an operation or playback needs servicing.
 * RU: Сократить ожидание только для операции или активного воспроизведения. */
static void wake_soon(int *wait_ms)
{
    if (*wait_ms < 0 || *wait_ms > AUDIO_POLL_MS)
    {
        *wait_ms = AUDIO_POLL_MS;
    }
}


/* EN: Consume the acknowledged result, then admit at most one new operation.
 * RU: Получить подтверждённый результат, затем принять не более одной операции. */
static FVM_Result pump(FVM_PairedAudio *audio, int running, size_t active, int *wait_ms)
{
    FVM_StyxPcmQueueWorkerStatus status;
    FVM_StyxPcmQueueOp op = FVM_STYX_QUEUE_NONE;
    size_t target, room, frames = 0, written = 0;
    FVM_Result result = fvm_styxrpc_pcm_queue_worker_poll(audio->worker, &status);
    if (result != FVM_OK)
    {
        return result;
    }
    if (status.state == FVM_STYX_QUEUE_FAILED || status.state == FVM_STYX_QUEUE_STOPPED ||
        status.state == FVM_STYX_QUEUE_STOPPING)
    {
        return FVM_ERROR;
    }
    if (status.state == FVM_STYX_QUEUE_COMPLETE)
    {
        result = fvm_styxrpc_pcm_queue_worker_take(audio->worker, &status);
        if (result != FVM_OK)
        {
            return result;
        }
        if (status.operation == FVM_STYX_QUEUE_SEND && status.result == FVM_OK)
        {
            audio->pending_frames = 0;
        }
        else if (status.result != FVM_OK &&
            !(status.operation == FVM_STYX_QUEUE_SEND && status.result == FVM_NOT_FOUND))
        {
            return status.result;
        }
    }
    else if (status.state != FVM_STYX_QUEUE_IDLE)
    {
        wake_soon(wait_ms);
        return FVM_OK;
    }
    if (!status.info_valid || !status.info.capacity_frames ||
        status.info.queued_frames > status.info.capacity_frames)
    {
        return FVM_ERROR;
    }
    target = audio->source.rate / AUDIO_AHEAD_DIVISOR;
    if (target > status.info.capacity_frames)
    {
        target = status.info.capacity_frames;
    }
    room = status.info.queued_frames < target ? target - status.info.queued_frames : 0;
    if (audio->clear_requested)
    {
        op = FVM_STYX_QUEUE_CLEAR;
    }
    else if (status.info.paused == running)
    {
        op = running ? FVM_STYX_QUEUE_RESUME : FVM_STYX_QUEUE_PAUSE;
    }
    else if (running)
    {
        if (!audio->pending_frames && active && room)
        {
            frames = sizeof(audio->pcm) / sizeof(audio->pcm[0]) / audio->source.channels;
            if (frames > room)
            {
                frames = room;
            }
            if (frames > active)
            {
                frames = active;
            }
            result = fvm_swf_sound_mixer_read(audio->mixer, frames, audio->pcm,
                sizeof(audio->pcm) / sizeof(audio->pcm[0]), &written);
            if (result != FVM_OK || written != frames * audio->source.channels)
            {
                return result == FVM_OK ? FVM_ERROR : result;
            }
            audio->pending_frames = frames;
        }
        if (audio->pending_frames && audio->pending_frames <= room)
        {
            op = FVM_STYX_QUEUE_SEND;
        }
        else if (audio->pending_frames || active || status.info.queued_frames)
        {
            op = FVM_STYX_QUEUE_STATUS;
        }
    }
    if (op != FVM_STYX_QUEUE_NONE)
    {
        result = fvm_styxrpc_pcm_queue_worker_request(audio->worker, op,
            op == FVM_STYX_QUEUE_SEND ? audio->pcm : NULL,
            op == FVM_STYX_QUEUE_SEND ? audio->pending_frames : 0);
        if (result != FVM_OK)
        {
            return result;
        }
        if (op == FVM_STYX_QUEUE_CLEAR)
        {
            audio->clear_requested = 0;
        }
        wake_soon(wait_ms);
    }
    return FVM_OK;
}


/* EN/RU: See player_audio.h. / См. player_audio.h. */
FVM_Result fvm_paired_audio_poll(FVM_PairedAudio *audio, FVM_StyxRpcPlayback *playback, int *wait_ms)
{
    size_t active = 0;
    FVM_Result result;
    int running = playback->state == PLAYBACK_RUNNING;
    if (!audio->source.path)
    {
        return FVM_OK;
    }
    if (audio->epoch != playback->scene_epoch)
    {
        result = activate(audio, playback);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (audio->retiring)
    {
        FVM_StyxPcmQueueWorkerStatus status;
        result = fvm_styxrpc_pcm_queue_worker_poll(audio->worker, &status);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!status.finished)
        {
            wake_soon(wait_ms);
            return FVM_OK;
        }
        fvm_styxrpc_pcm_queue_worker_destroy(audio->worker);
        audio->worker = NULL;
        audio->retiring = 0;
    }
    if (audio->unavailable || !audio->mixer)
    {
        return FVM_OK;
    }
    result = fvm_swf_sound_mixer_active_frames(audio->mixer, FVM_SWF_SOUND_MIXER_MAX_HORIZON, &active);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!audio->worker && active && running)
    {
        result = fvm_styxrpc_pcm_queue_worker_start(audio->session, audio->source.path,
            audio->source.rate, audio->source.channels, &audio->worker);
        if (result != FVM_OK)
        {
            fail(audio, result);
            return FVM_OK;
        }
    }
    if (audio->worker)
    {
        result = pump(audio, running, active, wait_ms);
        if (result != FVM_OK)
        {
            fail(audio, result);
            wake_soon(wait_ms);
        }
    }
    return FVM_OK;
}


/* EN/RU: See player_audio.h. / См. player_audio.h. */
void fvm_paired_audio_cancel(FVM_PairedAudio *audio)
{
    audio->pending_frames = 0;
    audio->clear_requested = 0;
    if (audio->worker)
    {
        fvm_styxrpc_pcm_queue_worker_stop(audio->worker);
        audio->retiring = 1;
    }
}


/* EN/RU: See player_audio.h. / См. player_audio.h. */
void fvm_paired_audio_destroy(FVM_PairedAudio *audio)
{
    fvm_paired_audio_cancel(audio);
    fvm_styxrpc_pcm_queue_worker_destroy(audio->worker);
    fvm_swf_sound_mixer_close(audio->mixer);
    audio->worker = NULL;
    audio->mixer = NULL;
    audio->retiring = 0;
}

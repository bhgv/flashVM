/* FlashVM: independent native StartSound snapshots with allocation-free incremental styled reads. */
#include "../core/runtime.hpp"
#include "sound_event_constants.h"
#include "sound_style.hpp"
#include "script_sound.h"
#include "sound_voice_pcm.hpp"
#include <cstring>
#include <cmath>
#include <climits>
#include "flashvm/swf_sound_output.h"
#include <new>


/* [GC:] Own native sample/envelope copies only; no context, managed roots or borrowed SWF bytes survive open. */
struct FVM_SWFSoundVoice
{
    fvm_detail::vector<short> samples; /* Decode one selected source interval once, without repeated copies. */
    fvm_detail::vector<FVM_SWFSoundEnvelope> points; /* Retain ordered independent gain/time records. */
    FVM_SWFSoundVoiceInfo info; /* Retain copied geometry and the next sequential frame position. */
    size_t segment;             /* Cache the current envelope interpolation segment across reads. */
    unsigned int source_id;  /* Original sound ID in a privately loaded dictionary. */
    unsigned long source;    /* Numeric detached dictionary identity. */
    unsigned long clip_scope; /* Numeric MovieClip scope, or zero when absent. */
    unsigned long script_instance; /* Native AVM1 identity or zero for an authored StartSound. */
    size_t stream_capacity; /* Reserved PCM channel values, or zero for a finite snapshot. */
    bool stream_open; /* The progressive producer may still add frames. */
    bool timeline;    /* PCM belongs to an authored child timeline. */
    bool compact_pcm; /* Output retains interpolation state independently of consumed PCM. */
    double gains[FVM_SCRIPT_SOUND_MATRIX_SIZE]; /* Initial stereo gains applied after conversion. */


    /* Initialize every progress field before partially fallible preparation. */
    FVM_SWFSoundVoice() : segment(0), source_id(0), source(0), clip_scope(0), script_instance(0), stream_capacity(0),
        stream_open(false), timeline(false), compact_pcm(false)
    {
        std::memset(&info, 0, sizeof(info));
        info.struct_size = sizeof(info);
        gains[FVM_SCRIPT_SOUND_LL] = gains[FVM_SCRIPT_SOUND_RR] = 1;
        gains[FVM_SCRIPT_SOUND_LR] = gains[FVM_SCRIPT_SOUND_RL] = 0;
    }
};


/* Compute exact native requested storage; fixed vectors allocate exactly once at their final sizes. */
static FVM_Result voice_charge(size_t frames, unsigned int channels, size_t points, size_t *out)
{
    size_t bytes = sizeof(FVM_SWFSoundVoice);
    if (points > ((size_t)-1 - bytes) / sizeof(FVM_SWFSoundEnvelope))
    {
        return FVM_OUT_OF_MEMORY;
    }
    bytes += points * sizeof(FVM_SWFSoundEnvelope);
    if (frames > ((size_t)-1 - bytes) / sizeof(short) / channels)
    {
        return FVM_OUT_OF_MEMORY;
    }
    *out = bytes + frames * channels * sizeof(short);
    return FVM_OK;
}


/* EN: Decode either an authored event or a linked sound into one bounded owned voice.
 * RU: Декодировать авторское событие или связанный звук в ограниченный голос. */
static FVM_Result prepare_voice(FVM_Context *context, const FVM_SWFSoundEvent &event, size_t ordinal,
    const FVM_ScriptSoundRequest *script, size_t budget, FVM_SWFSoundVoice **out)
{
    if (event.flags & FVM_SWF_SOUND_EVENT_STOP)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_SWFSoundInfo source;
    source.struct_size = sizeof(source);
    FVM_Result result = fvm_swf_sound_info(context, event.sound_id, &source);
    if (result != FVM_OK)
    {
        return result;
    }
    unsigned long first = 0;
    if (script)
    {
        const double offset = script->seconds * source.sample_rate;
        first = offset < source.sample_count ? static_cast<unsigned long>(offset) : source.sample_count;
    }
    else if (event.flags & FVM_SWF_SOUND_EVENT_IN_POINT)
    {
        FVM_Result position_result = fvm_swf_sound_position(event.in_point, source.sample_rate, &first);
        if (position_result != FVM_OK)
        {
            return position_result;
        }
    }
    unsigned long end = source.sample_count;
    if (event.flags & FVM_SWF_SOUND_EVENT_OUT_POINT)
    {
        unsigned long last = 0;
        FVM_Result position_result = fvm_swf_sound_position(event.out_point, source.sample_rate, &last);
        if (position_result != FVM_OK)
        {
            return position_result;
        }
        if (last >= source.sample_count)
        {
            return FVM_INVALID_ARGUMENT;
        }
        end = last + 1;
    }
    if (first > end)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int plays = event.flags & FVM_SWF_SOUND_EVENT_LOOPS ? event.loop_count : FVM_SWF_SOUND_EVENT_DEFAULT_PLAYS;
    size_t checked = 0;
    result = fvm_swf_sound_read_pcm(context, event.sound_id, first, 0, 0, 0, &checked);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t limit = context->runtime->config.memory_limit_bytes ? context->runtime->config.memory_limit_bytes
                                                               : FVM_SWF_DEFAULT_LIMIT;
    size_t envelope_bytes = event.envelope_count * sizeof(FVM_SWFSoundEnvelope);
    unsigned long frames = plays ? end - first : 0;
    if (envelope_bytes > limit || frames > (limit - envelope_bytes) / sizeof(short) / source.channels)
    {
        return FVM_OUT_OF_MEMORY;
    }
    size_t charge = 0;
    result = voice_charge((size_t)frames, source.channels, event.envelope_count, &charge);
    if (result != FVM_OK || charge > budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_SWFSoundVoice *voice = 0;
    try
    {
        voice = new FVM_SWFSoundVoice;
        voice->points.resize(event.envelope_count);
        for (size_t i = 0; i < voice->points.size(); ++i)
        {
            voice->points[i].struct_size = sizeof(voice->points[i]);
            result = fvm_swf_sound_event_envelope(context, ordinal, i, &voice->points[i]);
            if (result != FVM_OK || (i && voice->points[i].position_44 <= voice->points[i - 1].position_44))
            {
                delete voice;
                return result != FVM_OK ? result : FVM_INVALID_ARGUMENT;
            }
        }
        voice->samples.resize((size_t)frames * source.channels);
        result = fvm_swf_sound_read_pcm(context,
                                        event.sound_id,
                                        first,
                                        (size_t)frames,
                                        voice->samples.empty() ? 0 : voice->samples.begin(),
                                        voice->samples.size(),
                                        &checked);
        if (result != FVM_OK)
        {
            delete voice;
            return result;
        }
        voice->info.sound_id = event.sound_id;
        voice->info.flags = event.flags;
        voice->info.sample_rate = source.sample_rate;
        voice->info.channels = source.channels;
        voice->info.source_first = first;
        voice->info.frames_per_play = (size_t)(end - first);
        voice->info.play_count = plays;
        voice->info.finished = !plays || first == end;
        if (script)
        {
            voice->script_instance = script->instance;
            fvm_script_sound_voice_set_profile(voice, script);
        }
        *out = voice;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        delete voice;
        return FVM_OUT_OF_MEMORY;
    }
}


/* Capture one coherent event interval within an explicit native-object/PCM/envelope ceiling. */
extern "C" FVM_Result
fvm_swf_sound_voice_open_bounded(FVM_Context *context, size_t ordinal, size_t budget, FVM_SWFSoundVoice **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    FVM_SWFSoundEvent event;
    event.struct_size = sizeof(event);
    const FVM_Result result = fvm_swf_sound_event_at(context, ordinal, &event);
    return result == FVM_OK ? prepare_voice(context, event, ordinal, 0, budget, out) : result;
}


#include "sound_voice_pcm.inc"


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Result fvm_script_sound_open(FVM_Context *context, const FVM_ScriptSoundRequest *request,
    size_t budget, FVM_SWFSoundVoice **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!request || request->operation != FVM_SCRIPT_SOUND_START || !request->instance ||
        (request->stream_open && !request->pcm) ||
        !(request->seconds >= 0) || !request->plays || request->plays > FVM_SCRIPT_SOUND_MAX_PLAYS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (request->pcm)
    {
        return prepare_pcm(*request, budget, out);
    }
    FVM_SWFSoundEvent event;
    std::memset(&event, 0, sizeof(event));
    event.struct_size = sizeof(event);
    event.sound_id = request->sound_id;
    event.flags = FVM_SWF_SOUND_EVENT_LOOPS;
    event.loop_count = request->plays;
    return prepare_voice(context, event, 0, request, budget, out);
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" unsigned long fvm_script_sound_voice_gains(const FVM_SWFSoundVoice *voice, double *matrix, unsigned long *scope)
{
    std::memcpy(matrix, voice->gains, sizeof(voice->gains));
    *scope = voice->clip_scope;
    return voice->script_instance;
}


/* EN: Copy the voice's detached dictionary identity and local sound ID.
 * RU: Скопировать идентификатор отдельного словаря и номер звука. */
extern "C" void fvm_script_sound_voice_dictionary(const FVM_SWFSoundVoice *voice,
    unsigned long *source, unsigned int *id)
{
    *source = voice->source;
    *id = voice->source ? voice->source_id : voice->info.sound_id;
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" void fvm_script_sound_voice_set_profile(FVM_SWFSoundVoice *voice, const FVM_ScriptSoundRequest *request)
{
    voice->clip_scope = request->scope;
    if (request->source)
    {
        voice->source_id = voice->info.sound_id;
        voice->source = request->source;
        voice->info.sound_id = 0;
        voice->info.flags &= ~FVM_SWF_SOUND_EVENT_NO_MULTIPLE;
    }
    if (request->has_effective_gains)
    {
        std::memcpy(voice->gains, request->effective_gains, sizeof(voice->gains));
    }
    else
    {
        fvm_script_sound_gains(request->volume, request->transform, voice->gains);
    }
}


/* Preserve the existing runtime payload policy without imposing a new host object ceiling. */
extern "C" FVM_Result fvm_swf_sound_voice_open(FVM_Context *context, size_t ordinal, FVM_SWFSoundVoice **out)
{
    return fvm_swf_sound_voice_open_bounded(context, ordinal, (size_t)-1, out);
}


/* Inspect only owned exact-capacity vectors; no callback, allocation or source VM is involved. */
extern "C" FVM_Result fvm_swf_sound_voice_storage_info(const FVM_SWFSoundVoice *voice,
                                                       FVM_SWFSoundVoiceStorageInfo *out)
{
    if (!voice || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SWFSoundVoiceStorageInfo info;
    info.struct_size = sizeof(info);
    info.pcm_bytes = (voice->stream_capacity ? voice->stream_capacity : voice->samples.size()) * sizeof(short);
    info.envelope_bytes = voice->points.size() * sizeof(FVM_SWFSoundEnvelope);
    info.retained_bytes = sizeof(*voice) + info.pcm_bytes + info.envelope_bytes;
    *out = info;
    return FVM_OK;
}


/* Duplicate immutable PCM/envelopes and current playback progress without entering a source VM. */
extern "C" FVM_Result fvm_swf_sound_voice_clone(const FVM_SWFSoundVoice *source, size_t budget, FVM_SWFSoundVoice **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!source)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t bytes = 0;
    FVM_Result result = voice_charge(
        source->samples.size() / source->info.channels, source->info.channels, source->points.size(), &bytes);
    if (result != FVM_OK || bytes > budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_SWFSoundVoice *copy = 0;
    try
    {
        copy = new FVM_SWFSoundVoice;
        copy->points.resize(source->points.size());
        for (size_t i = 0; i < source->points.size(); ++i)
        {
            copy->points[i] = source->points[i];
        }
        copy->samples.resize(source->samples.size());
        if (!source->samples.empty())
        {
            std::memcpy(copy->samples.begin(), source->samples.begin(), source->samples.size() * sizeof(short));
        }
        copy->info = source->info;
        copy->segment = source->segment;
        copy->script_instance = source->script_instance;
        copy->clip_scope = source->clip_scope;
        copy->source_id = source->source_id;
        copy->source = source->source;
        copy->stream_capacity = source->stream_capacity ? copy->samples.size() : 0;
        copy->stream_open = source->stream_open;
        copy->timeline = source->timeline;
        copy->compact_pcm = source->compact_pcm;
        std::memcpy(copy->gains, source->gains, sizeof(copy->gains));
        *out = copy;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        delete copy;
        return FVM_OUT_OF_MEMORY;
    }
}


/* Copy progress transactionally; snapshot state remains independent of the originating VM. */
extern "C" FVM_Result fvm_swf_sound_voice_info(const FVM_SWFSoundVoice *voice, FVM_SWFSoundVoiceInfo *out)
{
    if (!voice || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = voice->info;
    return FVM_OK;
}


/* Count a fresh conversion grid using exact integer-valued double operations, not PCM reads. */
extern "C" FVM_Result fvm_swf_sound_voice_output_frames(const FVM_SWFSoundVoice *voice, unsigned int rate, double *out)
{
    if (!voice || !out || rate < FVM_SWF_SOUND_MIXER_MIN_RATE || rate > FVM_SWF_SOUND_MIXER_MAX_RATE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_SWFSoundVoiceInfo &info = voice->info;
    if (info.finished)
    {
        *out = 0;
        return FVM_OK;
    }
    double remaining = (double)info.frames_per_play * (info.play_count - info.play_index);
    if (remaining > FVM_SWF_SOUND_OUTPUT_MAX_CLOCK)
    {
        return FVM_UNSUPPORTED;
    }
    remaining -= (double)info.frame_in_play;
    /* fmod preserves the integral remainder even near the exact-frame accounting boundary. */
    double remainder = std::fmod(remaining, (double)info.sample_rate);
    double whole = (remaining - remainder) / info.sample_rate;
    double converted = whole * rate;
    if (converted > FVM_SWF_SOUND_OUTPUT_MAX_CLOCK)
    {
        return FVM_UNSUPPORTED;
    }
    double fraction = std::ceil(remainder * rate / info.sample_rate);
    if (converted > FVM_SWF_SOUND_OUTPUT_MAX_CLOCK - fraction)
    {
        return FVM_UNSUPPORTED;
    }
    *out = converted + fraction;
    return FVM_OK;
}


/* Reposition within the immutable selected interval; reconstruct envelope lookup lazily on read. */
extern "C" FVM_Result fvm_swf_sound_voice_seek(FVM_SWFSoundVoice *voice, unsigned int play, size_t frame)
{
    if (!voice)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (voice->stream_capacity)
    {
        return FVM_UNSUPPORTED;
    }
    bool empty = !voice->info.play_count || !voice->info.frames_per_play;
    if (empty)
    {
        if (play || frame)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else if (play > voice->info.play_count ||
             (play == voice->info.play_count ? frame != 0 : frame >= voice->info.frames_per_play))
    {
        return FVM_INVALID_ARGUMENT;
    }
    voice->info.play_index = play;
    voice->info.frame_in_play = frame;
    voice->info.finished = empty || play == voice->info.play_count;
    voice->segment = 0;
    return FVM_OK;
}


/* Produce a bounded sequential slice, with the same elapsed-time envelope as full rendering. */
extern "C" FVM_Result
fvm_swf_sound_voice_read(FVM_SWFSoundVoice *voice, size_t frames, short *out, size_t capacity, size_t *written)
{
    if (!written)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *written = 0;
    if (!voice || frames > capacity / voice->info.channels || (frames && !out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!frames)
    {
        return FVM_OK;
    }
    if (voice->info.finished)
    {
        return FVM_NOT_FOUND;
    }
    if (voice->stream_capacity)
    {
        *written = read_progressive_pcm(*voice, frames, out);
        return FVM_OK;
    }
    size_t count = 0;
    while (count < frames && !voice->info.finished)
    {
        double elapsed = (double)voice->info.play_index * voice->info.frames_per_play + voice->info.frame_in_play;
        double position = elapsed * FVM_SWF_SOUND_ENVELOPE_RATE / voice->info.sample_rate;
        for (unsigned int channel = 0; channel < voice->info.channels; ++channel)
        {
            double gain = fvm_swf_sound_gain(voice->points, voice->segment, position, channel, voice->info.channels);
            double value = voice->samples[voice->info.frame_in_play * voice->info.channels + channel] * gain /
                           FVM_SWF_SOUND_ENVELOPE_UNITY;
            if (value < FVM_SWF_SOUND_SHORT_MIN)
            {
                value = FVM_SWF_SOUND_SHORT_MIN;
            }
            if (value > FVM_SWF_SOUND_SHORT_MAX)
            {
                value = FVM_SWF_SOUND_SHORT_MAX;
            }
            out[count * voice->info.channels + channel] = (short)value;
        }
        ++count;
        if (++voice->info.frame_in_play == voice->info.frames_per_play)
        {
            voice->info.frame_in_play = 0;
            if (++voice->info.play_index == voice->info.play_count)
            {
                voice->info.finished = 1;
            }
        }
    }
    *written = count * voice->info.channels;
    return FVM_OK;
}


/* [GC:] Free only native snapshot allocations; never consult a context or enter host output. */
extern "C" FVM_Result fvm_swf_sound_voice_close(FVM_SWFSoundVoice *voice)
{
    delete voice;
    return FVM_OK;
}

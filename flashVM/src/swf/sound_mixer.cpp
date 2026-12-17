/* FlashVM: independent native event voices, explicit control delivery and saturated PCM mixing. */
#include "flashvm/swf_sound_mixer.h"
#include "sound_mixer_constants.h"
#include "sound_constants.h"
#include "script_sound.h"
#include "sound_voice_pcm.hpp"
#include "../details/vector.hpp"
#include <climits>
#include <cfloat>
#include <cstring>
#include <new>


/* EN: Each occupied slot owns one native PCM voice and independent playback progress.
 * RU: Каждая занятая ячейка владеет голосом PCM и отдельной позицией воспроизведения. */
struct FVM_SWFSoundMixerSlot
{
    FVM_SWFSoundVoice *voice;     /* Owned snapshot; null identifies a reusable slot. */
    unsigned int sound_id;        /* Source dictionary ID used by stop and SyncNoMultiple. */
    unsigned int source_rate;     /* Source clock from the prepared voice, unchanged by conversion. */
    unsigned int source_channels; /* One or two source channels used by the frame reader. */
    unsigned long phase;          /* Exact fractional source position, numerator with output-rate denominator. */
    size_t release_frames;        /* Total opt-in stop-by-ID release duration; zero means normal voice. */
    size_t release_left;          /* Remaining output frames including the zero endpoint. */
    unsigned int source_id;        /* Canonical ID inside a detached dictionary. */
    unsigned long source;          /* Nonzero for detached dictionary audio. */
    unsigned long clip_scope;      /* Numeric clip identity for a scoped Sound control. */
    unsigned long script_instance; /* AVM1 playback owner, or zero for timeline voices. */
    double gains[FVM_SCRIPT_SOUND_MATRIX_SIZE]; /* Native stereo routing including overall volume. */
    bool converted;               /* Use rational conversion only for mismatched source/output geometry. */
    bool streaming;               /* Keep source phase while more input can arrive. */
    bool timeline;                /* Authored timeline voice rather than a script Sound receiver. */
    bool held;                    /* Pause this voice without consuming samples or changing phase. */
    bool ready;                   /* Left/right lookahead has been initialized by a validated read. */
    bool left_valid;              /* A current source frame remains audible even after voice lookahead reaches
                         EOF. */
    bool right_valid;             /* The next source frame exists; sealed voices hold left at EOF. */
    long left[FVM_SWF_SOUND_MIXER_CHANNELS];  /* Channel-mapped current styled source frame. */
    long right[FVM_SWF_SOUND_MIXER_CHANNELS]; /* Channel-mapped next styled source frame. */
    double left_peak;              /* Loudest rendered left contribution in the latest mixer read. */
    double right_peak;             /* Loudest rendered right contribution in the latest mixer read. */


    /* Make construction/partial allocation cleanup safe before accepting any events. */
    FVM_SWFSoundMixerSlot()
        : voice(0), sound_id(0), source_rate(0), source_channels(0), phase(0), release_frames(0), release_left(0),
          source_id(0), source(0), clip_scope(0), script_instance(0), converted(false), streaming(false),
          timeline(false), held(false), ready(false), left_valid(false),
          right_valid(false), left_peak(0), right_peak(0)
    {
        gains[FVM_SCRIPT_SOUND_LL] = gains[FVM_SCRIPT_SOUND_RR] = 1;
        gains[FVM_SCRIPT_SOUND_LR] = gains[FVM_SCRIPT_SOUND_RL] = 0;
    }
};


/* [GC:] Store native owners only: no context pointer, managed root or borrowed SWF data. */
struct FVM_SWFSoundMixer
{
    FVM_SWFSoundMixerInfo info;     /* Fixed geometry and exact occupied slot count. */
    FVM_SWFSoundMixerConfig config; /* Immutable copied output policy, independent of legacy info ABI. */
    fvm_detail::vector<FVM_SWFSoundMixerSlot> slots; /* Allocate the complete slot table on create. */
    short source[FVM_SWF_SOUND_MIXER_CHUNK * FVM_SWF_SOUND_MIXER_CHANNELS]; /* One sequential voice slice. */
    double master[FVM_SCRIPT_SOUND_MATRIX_SIZE]; /* Overall routing before final saturation. */
    long sum[FVM_SWF_SOUND_MIXER_CHUNK * FVM_SWF_SOUND_MIXER_CHANNELS];     /* Unclipped sum of all active slices. */


    /* Zero publication state before any fallible slot allocation. */
    FVM_SWFSoundMixer()
    {
        std::memset(&info, 0, sizeof(info));
        info.struct_size = sizeof(info);
        std::memset(&config, 0, sizeof(config));
        config.struct_size = sizeof(config);
        master[FVM_SCRIPT_SOUND_LL] = master[FVM_SCRIPT_SOUND_RR] = 1;
        master[FVM_SCRIPT_SOUND_LR] = master[FVM_SCRIPT_SOUND_RL] = 0;
    }


    /* [GC:] Native snapshots remain releasable after every source VM has disappeared. */
    ~FVM_SWFSoundMixer()
    {
        for (size_t i = 0; i < slots.size(); ++i)
        {
            fvm_swf_sound_voice_close(slots[i].voice);
        }
    }
};


/* Accept only nominal rates supported by the existing SWF sound decoder. */
static bool mixer_rate(unsigned int rate)
{
    return rate == FVM_SWF_SOUND_RATE_5K || rate == FVM_SWF_SOUND_RATE_11K || rate == FVM_SWF_SOUND_RATE_22K ||
           rate == FVM_SWF_SOUND_RATE_44K;
}


/* Retire immediately or begin the configured release on one occupied slot. */
static void release_slot(FVM_SWFSoundMixer *, size_t);
static void retire(FVM_SWFSoundMixer *, size_t);


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" void fvm_script_sound_gains(int volume, const int *transform, double *gains)
{
    const int limit = FVM_SCRIPT_SOUND_GAIN_MAX;
    volume = volume < 0 ? 0 : volume > limit ? limit : volume;
    for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        const int coefficient = transform[i] < 0 ? 0 : transform[i] > limit ? limit : transform[i];
        gains[i] = static_cast<double>(volume * coefficient) / (limit * limit);
    }
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Result fvm_script_sound_mixer_control(FVM_SWFSoundMixer *mixer, FVM_ScriptSoundRequest *request)
{
    if (mixer && request && request->operation == FVM_SCRIPT_SOUND_MASTER)
    {
        for (size_t i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
        {
            const double gain = request->effective_gains[i];
            if (!(gain >= -DBL_MAX && gain <= DBL_MAX))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        std::memcpy(mixer->master, request->effective_gains, sizeof(mixer->master));
        return FVM_OK;
    }
    const bool levels = request && request->operation == FVM_SCRIPT_SOUND_LEVELS;
    const bool source_stop = request && request->operation == FVM_SCRIPT_SOUND_STOP && request->source;
    if (!mixer || !request ||
        (request->operation != FVM_SCRIPT_SOUND_TRANSFORM && request->operation != FVM_SCRIPT_SOUND_POSITION &&
         request->operation != FVM_SCRIPT_SOUND_STOP && !levels) ||
        (!request->instance && (levels || request->operation == FVM_SCRIPT_SOUND_POSITION || (!request->scope && !source_stop))) ||
        (request->routing_count && !request->routing))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (levels)
    {
        request->left_peak = request->right_peak = 0;
    }
    const bool scoped = !levels && request->operation != FVM_SCRIPT_SOUND_POSITION && request->scope;
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        FVM_SWFSoundMixerSlot &slot = mixer->slots[i];
        if (request->operation == FVM_SCRIPT_SOUND_TRANSFORM && request->routing_count)
        {
            if (slot.voice && slot.clip_scope && !slot.release_frames)
            {
                for (size_t j = 0; j < request->routing_count; ++j)
                {
                    if (slot.clip_scope == request->routing[j].scope)
                    {
                        std::memcpy(slot.gains, request->routing[j].gains, sizeof(slot.gains));
                        break;
                    }
                }
            }
            continue;
        }
        bool matches = scoped ? slot.clip_scope == request->scope : slot.script_instance == request->instance;
        if (source_stop)
        {
            matches = slot.source == request->source && (!scoped || matches);
        }
        if (!slot.voice || !matches || slot.release_frames)
        {
            continue;
        }
        if (request->operation == FVM_SCRIPT_SOUND_TRANSFORM)
        {
            if (request->has_effective_gains)
            {
                std::memcpy(slot.gains, request->effective_gains, sizeof(slot.gains));
            }
            else
            {
                fvm_script_sound_gains(request->volume, request->transform, slot.gains);
            }
        }
        else if (request->operation == FVM_SCRIPT_SOUND_STOP)
        {
            if (!request->sound_id || (request->source == slot.source && request->sound_id == slot.source_id))
            {
                release_slot(mixer, i);
            }
        }
        else if (levels)
        {
            request->left_peak = slot.left_peak;
            request->right_peak = slot.right_peak;
            break;
        }
        else
        {
            FVM_SWFSoundVoiceInfo progress;
            progress.struct_size = sizeof(progress);
            const FVM_Result result = fvm_swf_sound_voice_info(slot.voice, &progress);
            if (result != FVM_OK)
            {
                return result;
            }
            request->seconds = (static_cast<double>(progress.source_first) + progress.frame_in_play) /
                progress.sample_rate;
            break;
        }
    }
    return FVM_OK;
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" int fvm_script_sound_mixer_source_active(const FVM_SWFSoundMixer *mixer,
    unsigned long source, unsigned int sound_id)
{
    if (!mixer || !source || !sound_id)
    {
        return 0;
    }
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        const FVM_SWFSoundMixerSlot &slot = mixer->slots[i];
        if (slot.voice && !slot.release_frames && slot.source == source && slot.source_id == sound_id)
        {
            return 1;
        }
    }
    return 0;
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Result fvm_script_sound_mixer_append(FVM_SWFSoundMixer *mixer,
    const FVM_ScriptSoundRequest *request, size_t budget)
{
    if (!mixer || !request || request->operation != FVM_SCRIPT_SOUND_APPEND || !request->instance)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        FVM_SWFSoundMixerSlot &slot = mixer->slots[i];
        if (slot.voice && slot.script_instance == request->instance && fvm_script_sound_voice_stream_open(slot.voice))
        {
            const FVM_Result added = fvm_script_sound_voice_append(slot.voice, *request, budget);
            if (added != FVM_OK || request->stream_open)
            {
                return added;
            }
            FVM_SWFSoundVoiceInfo progress;
            progress.struct_size = sizeof(progress);
            const FVM_Result observed = fvm_swf_sound_voice_info(slot.voice, &progress);
            if (observed != FVM_OK)
            {
                return observed;
            }
            /* EN: A finite producer does not read a zero horizon after EOF.
             * RU: При нулевом горизонте конечный производитель больше не читает. */
            size_t remaining = progress.frames_per_play - progress.frame_in_play;
            if (slot.converted)
            {
                remaining += slot.left_valid + slot.right_valid;
            }
            if (!remaining || (slot.converted && slot.phase / mixer->info.sample_rate >= remaining))
            {
                retire(mixer, i);
            }
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" int fvm_script_sound_mixer_stream_active(const FVM_SWFSoundMixer *mixer, unsigned long instance)
{
    if (!mixer || !instance)
    {
        return 0;
    }
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        const FVM_SWFSoundMixerSlot &slot = mixer->slots[i];
        if (slot.voice && slot.streaming && slot.script_instance == instance)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Find a child timeline's native voice, or return the table length for a miss.
 * RU: Найти голос дочерней шкалы либо вернуть длину таблицы при отсутствии. */
static size_t timeline_slot(const FVM_SWFSoundMixer *mixer, unsigned long instance)
{
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        const FVM_SWFSoundMixerSlot &slot = mixer->slots[i];
        if (slot.voice && slot.timeline && slot.script_instance == instance)
        {
            return i;
        }
    }
    return mixer->slots.size();
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" int fvm_script_sound_mixer_timeline_active(const FVM_SWFSoundMixer *mixer, unsigned long instance)
{
    return mixer && timeline_slot(mixer, instance) < mixer->slots.size();
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" void fvm_script_sound_mixer_timeline_hold(FVM_SWFSoundMixer *mixer, unsigned long instance, int hold)
{
    if (mixer)
    {
        const size_t index = timeline_slot(mixer, instance);
        if (index < mixer->slots.size())
        {
            mixer->slots[index].held = hold != 0;
        }
    }
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" void fvm_script_sound_mixer_timeline_discard(FVM_SWFSoundMixer *mixer, unsigned long instance)
{
    if (mixer)
    {
        const size_t index = timeline_slot(mixer, instance);
        if (index < mixer->slots.size())
        {
            retire(mixer, index);
        }
    }
}


/* Retire exactly one occupied slot, releasing native PCM/envelope storage without allocation. */
static void retire(FVM_SWFSoundMixer *mixer, size_t slot)
{
    if (mixer->slots[slot].voice)
    {
        fvm_swf_sound_voice_close(mixer->slots[slot].voice);
        mixer->slots[slot].voice = 0;
        --mixer->info.active_voices;
    }
}


/* EN: Stop one voice according to mixer policy. / RU: Остановить голос по настройкам микшера. */
static void release_slot(FVM_SWFSoundMixer *mixer, size_t index)
{
    FVM_SWFSoundMixerSlot &slot = mixer->slots[index];
    if (slot.streaming || slot.timeline || !(mixer->config.flags & FVM_SWF_SOUND_MIXER_DECLICK))
    {
        retire(mixer, index);
    }
    else if (!slot.release_frames)
    {
        slot.release_frames = mixer->info.sample_rate / FVM_SWF_SOUND_RELEASE_DIVISOR;
        if (slot.release_frames < FVM_SWF_SOUND_RELEASE_MIN)
        {
            slot.release_frames = FVM_SWF_SOUND_RELEASE_MIN;
        }
        slot.release_left = slot.release_frames;
    }
}


/* Preserve legacy strict geometry; conversion requires the separate configured entry point. */
extern "C" FVM_Result
fvm_swf_sound_mixer_create(unsigned int rate, unsigned int channels, unsigned int capacity, FVM_SWFSoundMixer **out)
{
    FVM_SWFSoundMixerConfig config;
    config.struct_size = sizeof(config);
    config.sample_rate = rate;
    config.channels = channels;
    config.voice_capacity = capacity;
    config.flags = 0;
    return fvm_swf_sound_mixer_create_configured(&config, out);
}


/* Create a bounded owner; the policy and slot table are complete before any handle is published. */
extern "C" FVM_Result
fvm_swf_sound_mixer_create_bounded(const FVM_SWFSoundMixerConfig *config, size_t budget, FVM_SWFSoundMixer **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!config || config->struct_size != sizeof(*config) ||
        (config->flags & ~(FVM_SWF_SOUND_MIXER_CONVERT | FVM_SWF_SOUND_MIXER_DECLICK)) || !config->channels ||
        config->channels > FVM_SWF_SOUND_MIXER_CHANNELS || !config->voice_capacity ||
        config->voice_capacity > FVM_SWF_SOUND_MIXER_MAX_VOICES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (config->flags & FVM_SWF_SOUND_MIXER_CONVERT)
    {
        if (config->sample_rate < FVM_SWF_SOUND_MIXER_MIN_RATE || config->sample_rate > FVM_SWF_SOUND_MIXER_MAX_RATE)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else if (!mixer_rate(config->sample_rate))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (CHAR_BIT != FVM_SWF_SOUND_BYTE_BITS || sizeof(short) != FVM_SWF_SOUND_UI16_BYTES)
    {
        return FVM_UNSUPPORTED;
    }
    size_t fixed = sizeof(FVM_SWFSoundMixer);
    if (config->voice_capacity > ((size_t)-1 - fixed) / sizeof(FVM_SWFSoundMixerSlot))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fixed += config->voice_capacity * sizeof(FVM_SWFSoundMixerSlot);
    if (fixed > budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_SWFSoundMixer *mixer = 0;
    try
    {
        mixer = new FVM_SWFSoundMixer;
        mixer->slots.resize(config->voice_capacity);
        mixer->config = *config;
        mixer->info.sample_rate = config->sample_rate;
        mixer->info.channels = config->channels;
        mixer->info.voice_capacity = config->voice_capacity;
        *out = mixer;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        delete mixer;
        return FVM_OUT_OF_MEMORY;
    }
}


/* Retain the configured ABI without imposing an additional native-object storage ceiling. */
extern "C" FVM_Result fvm_swf_sound_mixer_create_configured(const FVM_SWFSoundMixerConfig *config,
                                                            FVM_SWFSoundMixer **out)
{
    return fvm_swf_sound_mixer_create_bounded(config, (size_t)-1, out);
}


/* Query the explicit policy without changing phase, voices or caller-owned configuration storage.
 */
extern "C" FVM_Result fvm_swf_sound_mixer_get_config(const FVM_SWFSoundMixer *mixer, FVM_SWFSoundMixerConfig *out)
{
    if (!mixer || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = mixer->config;
    return FVM_OK;
}


/* Stop one native sound identity without inspecting any source VM or device queue. */
extern "C" FVM_Result fvm_swf_sound_mixer_stop_id(FVM_SWFSoundMixer *mixer, unsigned int sound_id)
{
    if (!mixer || !sound_id || sound_id > FVM_SWF_SOUND_ID_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        if (mixer->slots[i].voice && mixer->slots[i].sound_id == sound_id)
        {
            release_slot(mixer, i);
        }
    }
    return FVM_OK;
}


/* Sum requested retained native storage, including releasing/converted lookahead owners. */
extern "C" FVM_Result fvm_swf_sound_mixer_storage_info(const FVM_SWFSoundMixer *mixer,
                                                       FVM_SWFSoundMixerStorageInfo *out)
{
    if (!mixer || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SWFSoundMixerStorageInfo info;
    info.struct_size = sizeof(info);
    info.fixed_bytes = sizeof(*mixer) + mixer->slots.size() * sizeof(FVM_SWFSoundMixerSlot);
    info.voice_bytes = 0;
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        if (mixer->slots[i].voice)
        {
            FVM_SWFSoundVoiceStorageInfo voice;
            voice.struct_size = sizeof(voice);
            FVM_Result result = fvm_swf_sound_voice_storage_info(mixer->slots[i].voice, &voice);
            if (result != FVM_OK)
            {
                return result;
            }
            if (voice.retained_bytes > (size_t)-1 - info.voice_bytes)
            {
                return FVM_OUT_OF_MEMORY;
            }
            info.voice_bytes += voice.retained_bytes;
        }
    }
    if (info.voice_bytes > (size_t)-1 - info.fixed_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    info.retained_bytes = info.fixed_bytes + info.voice_bytes;
    *out = info;
    return FVM_OK;
}


#include "sound_mixer_submit.inc"


#include "sound_mixer_read.inc"


/* Return copied activity without consulting a source context or a hardware clock. */
extern "C" FVM_Result fvm_swf_sound_mixer_info(const FVM_SWFSoundMixer *mixer, FVM_SWFSoundMixerInfo *out)
{
    if (!mixer || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = mixer->info;
    return FVM_OK;
}


/* Explicitly discard current software voices; a separate host operation must flush device queues.
 */
extern "C" FVM_Result fvm_swf_sound_mixer_stop_all(FVM_SWFSoundMixer *mixer)
{
    if (!mixer)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < mixer->slots.size(); ++i)
    {
        retire(mixer, i);
    }
    return FVM_OK;
}


/* [GC:] Finish native ownership; no callbacks, allocation or context access occur. */
extern "C" void fvm_swf_sound_mixer_close(FVM_SWFSoundMixer *mixer)
{
    delete mixer;
}

/* Copyright (c) 2026 bhgv
 * EN: Convert FLV PCM and MPEG tags into one bounded stream-local timeline.
 * RU: Преобразовывать теги PCM и MPEG из FLV в ограниченную звуковую шкалу.
 */
#include "flv_audio.hpp"
#include "flv_audio_constants.h"
#include "../../core/execution_work_scope.hpp"
#include "../../swf/sound_pcm.hpp"
#include "../../multimedia/audio/flv_aac.hpp"
#include "../linked_sound_completion.hpp"
#include <cstring>

namespace
{


/* EN: Ignore unimplemented codec entries without suppressing their companion video.
 * RU: Пропустить неподдерживаемый звуковой формат, сохранив воспроизведение видео. */
bool supported(unsigned format)
{
    return format == FVM_FLV_AUDIO_PCM_LE || format == FVM_FLV_AUDIO_PCM_NATIVE ||
           format == FVM_FLV_AUDIO_MP3 || format == FVM_FLV_AUDIO_MP3_8K;
}


/* EN: Extract the nominal PCM rate for a validated audio descriptor.
 * RU: Извлечь номинальную частоту PCM из проверенного дескриптора записи. */
unsigned int pcm_rate(unsigned descriptor)
{
    const unsigned int rates[] = {FVM_SWF_SOUND_RATE_5K, FVM_SWF_SOUND_RATE_11K,
                                  FVM_SWF_SOUND_RATE_22K, FVM_SWF_SOUND_RATE_44K};
    return rates[(descriptor & FVM_SWF_SOUND_RATE_MASK) >> FVM_SWF_SOUND_RATE_SHIFT];
}
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
bool FVM_FLVAudio::tag_start(unsigned long elapsed, unsigned int rate, size_t current, size_t bound, size_t &start)
{
    const double position = static_cast<double>(elapsed) * rate / FVM_FLV_AUDIO_CLOCK;
    const double tolerance = FVM_FLV_AUDIO_JITTER_MS * rate / FVM_FLV_AUDIO_CLOCK;
    if (position >= current - tolerance && position <= current + tolerance)
    {
        start = current;
    }
    else if (position <= bound)
    {
        start = static_cast<size_t>(position + 0.5);
    }
    else
    {
        return false;
    }
    return true;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_FLVAudio::FVM_FLVAudio()
    : decoder_(0), aac_(0), reserved_(0), scheduled_(0), first_(0), last_(0), instance_(0), seek_time_(-1), rate_(0), channels_(0),
      format_(0), positioned_(false), aac_unavailable_(false), active_(false)
{
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_FLVAudio::~FVM_FLVAudio()
{
    delete decoder_;
    fvm_flv_aac_close(aac_);
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
void FVM_FLVAudio::reset()
{
    delete decoder_;
    decoder_ = 0;
    fvm_flv_aac_close(aac_);
    aac_ = 0;
    fvm_detail::vector<short>().swap(pcm_);
    reserved_ = scheduled_ = 0;
    first_ = last_ = instance_ = 0;
    seek_time_ = -1;
    rate_ = channels_ = format_ = 0;
    positioned_ = aac_unavailable_ = active_ = false;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
size_t FVM_FLVAudio::count() const
{
    return channels_ ? pcm_.size() / channels_ : 0;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::grow(size_t start, size_t frames, unsigned channels, size_t budget, size_t &skip)
{
    const size_t existing = pcm_.size() / channels;
    const size_t max_frames = budget / sizeof(short) / channels;
    if (start > max_frames || frames > max_frames - start)
    {
        return FVM_INVALID_ARGUMENT;
    }
    skip = existing > start ? existing - start : 0;
    if (skip >= frames)
    {
        skip = frames;
        return FVM_OK;
    }
    const size_t desired = (start + frames) * channels;
    if (desired > reserved_)
    {
        const size_t max_values = max_frames * channels;
        size_t rounded = reserved_ > max_values / 2 ? max_values : reserved_ * 2;
        if (rounded < desired)
        {
            rounded = desired;
        }
        pcm_.reserve(rounded);
        reserved_ = rounded;
    }
    pcm_.resize(desired); /* Vector initialization inserts exact silence before a timestamp gap. */
    return FVM_OK;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::append(FVM_Context *context, const unsigned char *data, size_t size, unsigned long timestamp)
{
    if (!data || size < FVM_FLV_AUDIO_HEADER_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned descriptor = *data++;
    const unsigned format = descriptor >> FVM_SWF_SOUND_FORMAT_SHIFT;
    size -= FVM_FLV_AUDIO_HEADER_BYTES;
    const size_t configured = context->runtime->config.memory_limit_bytes;
    const size_t budget = configured && configured < FVM_FLV_AUDIO_PCM_BYTES ? configured : FVM_FLV_AUDIO_PCM_BYTES;
    if (format == FVM_FLV_AUDIO_AAC)
    {
        try
        {
            return aac_packet(data, size, timestamp, budget);
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    if (!supported(format) || !size)
    {
        return FVM_OK;
    }
    if (channels_ && (format != format_ || timestamp < last_))
    {
        return FVM_INVALID_ARGUMENT;
    }

    const bool mp3 = format == FVM_FLV_AUDIO_MP3 || format == FVM_FLV_AUDIO_MP3_8K;
    FVM_SWFMP3Frame geometry;
    if (mp3)
    {
        const FVM_Result probe = fvm_swf_mp3_probe(data, size, &geometry);
        if (probe != FVM_OK)
        {
            return probe;
        }
        if (format == FVM_FLV_AUDIO_MP3_8K && geometry.rate != FVM_FLV_AUDIO_MP3_8K_RATE)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else
    {
        geometry.rate = pcm_rate(descriptor);
        geometry.channels = descriptor & FVM_SWF_SOUND_STEREO_MASK ? FVM_SWF_SOUND_STEREO_CHANNELS
                                                                   : FVM_SWF_SOUND_MONO_CHANNELS;
    }
    if (channels_ && (geometry.rate != rate_ || geometry.channels != channels_))
    {
        return FVM_INVALID_ARGUMENT;
    }

    const size_t saved = pcm_.size();
    const unsigned long base = channels_ ? first_ : timestamp;
    size_t start = 0;
    if (!tag_start(timestamp - base, geometry.rate, count(), budget / sizeof(short) / geometry.channels, start))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    try
    {
        FVM_Result result = FVM_OK;
        if (mp3)
        {
            FVM_SWFMP3Decoder staged;
            if (decoder_)
            {
                staged = *decoder_;
            }
            size_t at = 0;
            while (at < size && result == FVM_OK)
            {
                FVM_SWFMP3Frame packet;
                result = work.step();
                if (result != FVM_OK)
                {
                    break;
                }
                result = staged.decode(data + at, size - at, &packet);
                if (result != FVM_OK)
                {
                    break;
                }
                if (packet.rate != geometry.rate || packet.channels != geometry.channels)
                {
                    result = FVM_INVALID_ARGUMENT;
                    break;
                }
                size_t skip = 0;
                result = grow(start, packet.samples, packet.channels, budget, skip);
                if (result == FVM_OK && skip < packet.samples)
                {
                    std::memcpy(pcm_.begin() + (start + skip) * packet.channels,
                                staged.pcm + skip * packet.channels,
                                (packet.samples - skip) * packet.channels * sizeof(short));
                }
                start += packet.samples;
                at += packet.bytes;
            }
            if (result == FVM_OK)
            {
                if (!decoder_)
                {
                    decoder_ = new FVM_SWFMP3Decoder;
                }
                *decoder_ = staged;
            }
        }
        else
        {
            FVM_SWFSoundInfo info;
            std::memset(&info, 0, sizeof(info));
            info.format = format == FVM_FLV_AUDIO_PCM_LE ? FVM_SWF_SOUND_PCM_LE : FVM_SWF_SOUND_PCM_NATIVE;
            info.bits_per_sample = descriptor & FVM_SWF_SOUND_SIZE_MASK ? FVM_SWF_SOUND_BITS_16 : FVM_SWF_SOUND_BITS_8;
            info.channels = geometry.channels;
            info.data = data;
            const size_t unit = (info.bits_per_sample / FVM_SWF_SOUND_BYTE_BITS) * info.channels;
            if (size % unit)
            {
                return FVM_INVALID_ARGUMENT;
            }
            info.sample_count = static_cast<unsigned long>(size / unit);
            size_t skip = 0;
            result = grow(start, info.sample_count, info.channels, budget, skip);
            for (size_t frame = skip; frame < info.sample_count && result == FVM_OK; )
            {
                result = work.step();
                if (result != FVM_OK)
                {
                    break;
                }
                const size_t left = info.sample_count - frame;
                const size_t take = left < FVM_FLV_AUDIO_WORK_BLOCK ? left : FVM_FLV_AUDIO_WORK_BLOCK;
                size_t written = 0;
                result = fvm_swf_sound_decode_pcm(info, static_cast<unsigned long>(frame), take,
                    pcm_.begin() + (start + frame) * info.channels, take * info.channels, &written);
                frame += take;
            }
        }
        if (result != FVM_OK)
        {
            pcm_.resize(saved);
            return result;
        }
        first_ = base;
        last_ = timestamp;
        rate_ = geometry.rate;
        channels_ = geometry.channels;
        format_ = format;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        pcm_.resize(saved);
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
bool FVM_FLVAudio::has_samples() const
{
    return !pcm_.empty();
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
unsigned long FVM_FLVAudio::first_time() const
{
    return first_;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
double FVM_FLVAudio::end_time(unsigned long origin) const
{
    if (!has_samples())
    {
        return 0;
    }
    const double end = static_cast<double>(first_) - origin + count() * FVM_FLV_AUDIO_CLOCK / rate_;
    return end > 0 ? end : 0;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
void FVM_FLVAudio::seek(double time_ms, unsigned long origin)
{
    seek_time_ = time_ms + origin;
    scheduled_ = 0;
    positioned_ = false; /* The requested sample may arrive after this seek. */
}


/* [GC:] EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::play(FVM_Context *context, FVM_Object *target, double time_ms, unsigned long origin,
    bool source_complete)
{
    if (!has_samples() || time_ms + origin < first_ || context->movieclip_sound_busy)
    {
        return FVM_OK;
    }
    const size_t frames = count();
    if (!positioned_)
    {
        const double start_time = seek_time_ < 0 ? origin : seek_time_;
        const double frame = (start_time - first_) * rate_ / FVM_FLV_AUDIO_CLOCK;
        if (frame >= frames && !source_complete)
        {
            return FVM_OK;
        }
        scheduled_ = frame >= frames ? frames : frame > 0 ? static_cast<size_t>(frame) : 0;
        positioned_ = true;
    }
    if (!context->script_sound_callback)
    {
        scheduled_ = frames;
        return FVM_OK;
    }
    if (scheduled_ >= frames)
    {
        return FVM_OK;
    }
    if (!instance_)
    {
        if (context->script_sound_sequence == FVM_SCRIPT_SOUND_MAX_TICKET)
        {
            return FVM_OUT_OF_MEMORY;
        }
        instance_ = ++context->script_sound_sequence;
    }
    FVM_ScriptSoundRequest request;
    std::memset(&request, 0, sizeof(request));
    request.instance = instance_;
    FVM_Object *root = context->swf_root ? context->swf_root : target;
    if (active_)
    {
        request.operation = FVM_SCRIPT_SOUND_POSITION;
        request.seconds = -1; /* A retired or unavailable host voice leaves the sentinel unchanged. */
        const FVM_Result result = fvm_linked_sound_deliver(context, root, request);
        if (result != FVM_OK || request.seconds >= 0)
        {
            return result;
        }
        active_ = false;
    }

    const size_t available = frames - scheduled_;
    const size_t limit = rate_ / (source_complete ? FVM_FLV_AUDIO_SLICE_DIVISOR : FVM_FLV_AUDIO_LIVE_SLICE_DIVISOR);
    request.operation = FVM_SCRIPT_SOUND_START;
    request.seconds = 0;
    request.plays = 1;
    request.volume = FVM_SCRIPT_SOUND_GAIN_MAX;
    request.transform[FVM_SCRIPT_SOUND_LL] = request.transform[FVM_SCRIPT_SOUND_RR] = FVM_SCRIPT_SOUND_GAIN_MAX;
    request.pcm = pcm_.begin() + scheduled_ * channels_;
    request.pcm_frames = available < limit ? available : limit;
    request.pcm_rate = rate_;
    request.pcm_channels = channels_;
    const FVM_Result result = fvm_linked_sound_deliver(context, root, request);
    if (result == FVM_OK || result == FVM_UNSUPPORTED)
    {
        scheduled_ += request.pcm_frames;
        active_ = result == FVM_OK;
        return FVM_OK;
    }
    return result;
}


/* [GC:] EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::stop(FVM_Context *context, FVM_Object *target)
{
    if (!active_)
    {
        return FVM_OK;
    }
    FVM_ScriptSoundRequest request;
    std::memset(&request, 0, sizeof(request));
    request.operation = FVM_SCRIPT_SOUND_STOP;
    request.instance = instance_;
    FVM_Result result = fvm_linked_sound_deliver(context, context->swf_root ? context->swf_root : target, request);
    if (result == FVM_OK || result == FVM_UNSUPPORTED)
    {
        active_ = false;
        result = FVM_OK;
    }
    return result;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
bool FVM_FLVAudio::finished() const
{
    return scheduled_ >= count();
}

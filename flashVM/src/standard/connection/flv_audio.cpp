/* Copyright (c) 2026 bhgv
 * EN: Convert FLV PCM, ADPCM and MPEG tags into one bounded stream-local timeline.
 * RU: Преобразовывать теги PCM, ADPCM и MPEG из FLV в ограниченную звуковую шкалу.
 */
#include "flv_audio.hpp"
#include "flv_audio_constants.h"
#include "../../core/execution_work_scope.hpp"
#include "../../swf/sound_pcm.hpp"
#include "../../multimedia/audio/flv_codec.hpp"
#include "../linked_sound_completion.hpp"
#include <cstring>

namespace
{


/* EN: Ignore unimplemented codec entries without suppressing their companion video.
 * RU: Пропустить неподдерживаемый звуковой формат, сохранив воспроизведение видео. */
bool supported(unsigned format)
{
    return format == FVM_FLV_AUDIO_PCM_LE || format == FVM_FLV_AUDIO_PCM_NATIVE || format == FVM_FLV_AUDIO_ADPCM ||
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
    : decoder_(0), aac_(0), nellymoser_(0), reserved_(0), scheduled_(0), voice_first_(0), first_(0), last_(0),
      instance_(0), seek_time_(-1), rate_(0), channels_(0), format_(0), positioned_(false),
      aac_unavailable_(false), active_(false), stream_open_(false)
{
    gains_[FVM_SCRIPT_SOUND_LL] = gains_[FVM_SCRIPT_SOUND_RR] = 1;
    gains_[FVM_SCRIPT_SOUND_LR] = gains_[FVM_SCRIPT_SOUND_RL] = 0;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_FLVAudio::~FVM_FLVAudio()
{
    delete decoder_;
    fvm_flv_codec_close(aac_);
    fvm_flv_codec_close(nellymoser_);
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
void FVM_FLVAudio::reset()
{
    delete decoder_;
    decoder_ = 0;
    fvm_flv_codec_close(aac_);
    fvm_flv_codec_close(nellymoser_);
    aac_ = 0;
    nellymoser_ = 0;
    fvm_detail::vector<short>().swap(pcm_);
    reserved_ = scheduled_ = voice_first_ = 0;
    first_ = last_ = instance_ = 0;
    seek_time_ = -1;
    rate_ = channels_ = format_ = 0;
    positioned_ = aac_unavailable_ = active_ = stream_open_ = false;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
size_t FVM_FLVAudio::count() const
{
    return channels_ ? pcm_.size() / channels_ : 0;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
size_t FVM_FLVAudio::frame_at(double time_ms) const
{
    const double frame = (time_ms - first_) * rate_ / FVM_FLV_AUDIO_CLOCK;
    const size_t frames = count();
    return frame >= frames ? frames : frame > 0 ? static_cast<size_t>(frame) : 0;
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
    if (format >= FVM_FLV_AUDIO_NELLYMOSER_16K && format <= FVM_FLV_AUDIO_NELLYMOSER)
    {
        if (format == FVM_FLV_AUDIO_NELLYMOSER && (descriptor & FVM_SWF_SOUND_STEREO_MASK))
        {
            return FVM_OK;
        }
        unsigned int rate = pcm_rate(descriptor);
        if (format == FVM_FLV_AUDIO_NELLYMOSER_16K)
        {
            rate = FVM_FLV_AUDIO_NELLYMOSER_RATE_16K;
        }
        else if (format == FVM_FLV_AUDIO_NELLYMOSER_8K)
        {
            rate = FVM_FLV_AUDIO_NELLYMOSER_RATE_8K;
        }
        return nellymoser_packet(context, format, rate, data, size, timestamp, budget);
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
            result = pcm_packet(data, size, descriptor, geometry.channels, start, budget, work);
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
unsigned int FVM_FLVAudio::codec() const
{
    return format_;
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

#include "flv_audio_stream.inc"

/* [GC:] EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::play(FVM_Context *context, FVM_Object *target, double time_ms, unsigned long origin,
    bool source_complete, double shared_end)
{
    if (!has_samples() || time_ms + origin < first_ || context->movieclip_sound_busy)
    {
        return FVM_OK;
    }
    const size_t frames = count();
    if (!positioned_)
    {
        const double start_time = seek_time_ < 0 ? origin : seek_time_;
        const size_t frame = frame_at(start_time);
        if (frame >= frames && !source_complete)
        {
            return FVM_OK;
        }
        scheduled_ = frame;
        positioned_ = true;
    }
    if (!context->script_sound_callback)
    {
        scheduled_ = frames;
        active_ = stream_open_ = false;
        return FVM_OK;
    }
    const bool synchronize = shared_end >= 0;
    const size_t boundary = synchronize && !source_complete ? frame_at(shared_end + origin) : frames;
    if (scheduled_ >= boundary && (!synchronize || !active_))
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
    if (synchronize && context->script_sound_progressive)
    {
        return play_stream(context, root, frame_at(time_ms + origin), boundary, source_complete);
    }
    if (active_)
    {
        request.operation = FVM_SCRIPT_SOUND_POSITION;
        request.seconds = -1; /* A retired or unavailable host voice leaves the sentinel unchanged. */
        const FVM_Result result = fvm_linked_sound_deliver(context, root, request);
        if (result != FVM_OK || request.seconds >= 0)
        {
            return result;
        }
        active_ = stream_open_ = false;
    }
    if (synchronize && scheduled_ < boundary)
    {
        const size_t cursor = frame_at(time_ms + origin);
        const size_t tolerance = rate_ / FVM_FLV_AUDIO_SYNC_DIVISOR;
        const bool draining_buffer = !source_complete && cursor >= boundary;
        if (!draining_buffer && cursor > scheduled_ && cursor - scheduled_ > tolerance)
        {
            scheduled_ = cursor < boundary ? cursor : boundary;
        }
        else if (scheduled_ > cursor && scheduled_ - cursor > tolerance)
        {
            return FVM_OK;
        }
    }
    if (scheduled_ >= boundary)
    {
        return FVM_OK;
    }
    const size_t available = boundary - scheduled_;
    const size_t limit = rate_ / (source_complete && !synchronize ?
        FVM_FLV_AUDIO_SLICE_DIVISOR : FVM_FLV_AUDIO_LIVE_SLICE_DIVISOR);
    request.operation = FVM_SCRIPT_SOUND_START;
    request.seconds = 0;
    request.plays = 1;
    request.volume = FVM_SCRIPT_SOUND_GAIN_MAX;
    request.transform[FVM_SCRIPT_SOUND_LL] = request.transform[FVM_SCRIPT_SOUND_RR] = FVM_SCRIPT_SOUND_GAIN_MAX;
    route(request);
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
        active_ = stream_open_ = false;
        result = FVM_OK;
    }
    return result;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
void FVM_FLVAudio::route(FVM_ScriptSoundRequest &request) const
{
    request.has_effective_gains = 1;
    std::memcpy(request.effective_gains, gains_, sizeof(gains_));
}


/* [GC:] EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::set_gains(FVM_Context *context, FVM_Object *target, const double *gains)
{
    if (active_)
    {
        FVM_ScriptSoundRequest request = {};
        request.operation = FVM_SCRIPT_SOUND_TRANSFORM;
        request.instance = instance_;
        request.has_effective_gains = 1;
        std::memcpy(request.effective_gains, gains, sizeof(gains_));
        const FVM_Result result = fvm_linked_sound_deliver(context, context->swf_root ? context->swf_root : target, request);
        if (result != FVM_OK && result != FVM_UNSUPPORTED)
        {
            return result;
        }
    }
    std::memcpy(gains_, gains, sizeof(gains_));
    return FVM_OK;
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
bool FVM_FLVAudio::finished(bool drain) const
{
    return scheduled_ >= count() && (!drain || !active_);
}

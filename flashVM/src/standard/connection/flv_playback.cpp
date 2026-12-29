/* Copyright (c) 2026 bhgv
 * EN: Parse FLV 1 framing and route indexed packets through existing decoders.
 * RU: Разбирать FLV 1 и направлять индексированные пакеты в существующие декодеры.
 */
#include "flv_playback.hpp"
#include "flv_playback_constants.h"
#include "../../core/execution_work_scope.hpp"
#include "../shared/sol.hpp"
#include <cstring>


namespace
{

/* EN: Read count validated bytes as an unsigned big-endian field.
 * RU: Прочитать count проверенных байтов в порядке от старшего к младшему. */
unsigned long read_field(const unsigned char *bytes, unsigned count)
{
    unsigned long value = 0;
    for (unsigned i = 0; i < count; ++i)
    {
        value = (value << 8) | bytes[i];
    }
    return value;
}


/* EN: Validate a video tag and retain its range into media's source bytes.
 * RU: Проверить видеозапись и сохранить её диапазон в буфере media. */
FVM_Result video(FVM_FLVPlayback &media, const unsigned char *body, size_t offset,
    size_t size, unsigned long timestamp)
{
    if (size <= 1 || size - 1 > FVM_VIDEO_MAX_PACKET || media.frames.size() >= FVM_FLV_MAX_FRAMES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned descriptor = body[offset++];
    const unsigned codec = descriptor & FVM_FLV_CODEC_MASK;
    const unsigned kind = descriptor >> FVM_FLV_FRAME_SHIFT;
    if (codec == FVM_FLV_AVC_CODEC)
    {
        return media.append_avc(body, offset, size - 1, timestamp, kind);
    }
    if (media.codec == FVM_FLV_AVC_CODEC || codec < FVM_VIDEO_SORENSON || codec > FVM_VIDEO_SCREEN2 || !fvm_video_decoder_has(codec))
    {
        return FVM_UNSUPPORTED;
    }
    if (kind < FVM_FLV_KEYFRAME || kind > FVM_FLV_DISPOSABLE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    --size;
    const bool screen = codec == FVM_VIDEO_SCREEN || codec == FVM_VIDEO_SCREEN2;
    const bool vp6 = codec == FVM_VIDEO_VP6 || codec == FVM_VIDEO_VP6_ALPHA;
    if ((screen && size < FVM_FLV_SCREEN_HEADER_BYTES) || (vp6 && size <= FVM_FLV_VP6_ADJUSTMENT_BYTES))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned width = screen ? read_field(body + offset, 2) & FVM_FLV_SCREEN_EXTENT : 0;
    const unsigned height = screen ? read_field(body + offset + 2, 2) & FVM_FLV_SCREEN_EXTENT : 0;
    const unsigned crop = vp6 ? body[offset] : 0;
    if (vp6)
    {
        offset += FVM_FLV_VP6_ADJUSTMENT_BYTES;
        size -= FVM_FLV_VP6_ADJUSTMENT_BYTES;
    }
    const bool key = kind == FVM_FLV_KEYFRAME;
    if (media.frames.empty())
    {
        if (!key || (screen && (!width || !height || width > FVM_VIDEO_MAX_EXTENT ||
            height > FVM_VIDEO_MAX_EXTENT)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        media.width = width;
        media.height = height;
        media.codec = codec;
        media.adjustment = crop;
    }
    else if (codec != media.codec || (screen && (width != media.width || height != media.height)) ||
        (vp6 && crop != media.adjustment) || timestamp < media.frames.back().time)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_FLVFrame frame = {offset, size, key ? media.frames.size() : media.frames.back().key, timestamp,
        static_cast<double>(timestamp)};
    media.frames.push_back(frame);
    return FVM_OK;
}


/* EN: Skip one known AMF0 event name without decoding arbitrary script data.
 * RU: Пропустить известное имя события AMF0 без декодирования посторонних данных. */
bool script_name(const unsigned char *&body, size_t &size, const char *name)
{
    const size_t count = std::strlen(name);
    if (size < FVM_FLV_SHORT_STRING_BYTES + count || body[0] != fvm_sol::STRING ||
        read_field(body + 1, 2) != count || std::memcmp(body + FVM_FLV_SHORT_STRING_BYTES, name, count))
    {
        return false;
    }
    body += FVM_FLV_SHORT_STRING_BYTES + count;
    size -= FVM_FLV_SHORT_STRING_BYTES + count;
    return true;
}


/* EN: Index the first onMetaData value by offset, permitting an encoder wrapper.
 * RU: Сохранить смещение первого значения onMetaData, учитывая обёртку кодировщика. */
void metadata(FVM_FLVPlayback &media, const unsigned char *body, size_t size)
{
    if (media.metadata_size || size > FVM_SOL_MAX_BYTES)
    {
        return;
    }
    script_name(body, size, "@setDataFrame");
    if (script_name(body, size, "onMetaData") && size && (body[0] == fvm_sol::ARRAY || body[0] == fvm_sol::OBJECT))
    {
        media.metadata_offset = static_cast<size_t>(body - media.bytes.begin());
        media.metadata_size = size;
    }
}
}


/* EN: Start without source or decoder. / RU: Начать без источника и декодера. */
FVM_FLVPlayback::FVM_FLVPlayback() : decoder(0), next(0), decoded_frames(0), parsed(0), origin(0), codec(0), adjustment(0),
    metadata_offset(0), oriented(false), rotation(0), metadata_size(0), width(0), height(0), clear_frame(false)
{
}


/* EN: Release decoder history. / RU: Освободить историю декодера. */
FVM_FLVPlayback::~FVM_FLVPlayback()
{
    fvm_video_decoder_destroy(decoder);
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
void FVM_FLVPlayback::reset()
{
    fvm_video_decoder_destroy(decoder);
    decoder = 0;
    next = parsed = 0;
    decoded_frames = 0;
    origin = codec = adjustment = 0;
    oriented = false;
    rotation = 0;
    metadata_offset = metadata_size = 0;
    FVM_MP4Metadata().swap(mp4);
    clear_frame = false;
    avc.reset();
    audio.reset();
    width = height = 0;
    fvm_detail::vector<unsigned char>().swap(bytes);
    fvm_detail::vector<FVM_FLVFrame>().swap(frames);
    fvm_detail::vector<unsigned char>().swap(pixels);
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
bool FVM_FLVPlayback::ready() const
{
    return !frames.empty() || audio.has_samples();
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
unsigned long FVM_FLVPlayback::first_time() const
{
    if (frames.empty() || (audio.has_samples() && audio.first_time() < frames[0].time))
    {
        return audio.first_time();
    }
    return frames[0].time;
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
double FVM_FLVPlayback::end_time(bool complete) const
{
    double video_end = frames.empty() || frames.back().time < origin ? 0 :
        static_cast<double>(frames.back().time - origin);
    if (codec == FVM_FLV_AVC_CODEC && !frames.empty())
    {
        const double presentation_end = avc.last_presentation > origin ? avc.last_presentation - origin : 0;
        video_end = (complete || avc.eos || presentation_end < video_end) ? presentation_end : video_end;
    }
    const double audio_end = audio.end_time(origin);
    if (!complete && !frames.empty() && audio.has_samples())
    {
        return video_end < audio_end ? video_end : audio_end;
    }
    return video_end > audio_end ? video_end : audio_end;
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
double FVM_FLVPlayback::seek(double time_ms)
{
    if (codec == FVM_FLV_AVC_CODEC && !frames.empty())
    {
        return seek_avc(time_ms);
    }
    size_t begin = 0, end = frames.size();
    while (begin < end)
    {
        const size_t middle = begin + (end - begin) / 2;
        if (frames[middle].time <= origin + time_ms)
        {
            begin = middle + 1;
        }
        else
        {
            end = middle;
        }
    }
    next = begin ? frames[begin - 1].key : 0;
    double position = time_ms;
    if (begin)
    {
        position = frames[next].time >= origin ? static_cast<double>(frames[next].time - origin) : 0;
    }
    clear_frame = !begin && !pixels.empty();
    fvm_video_decoder_destroy(decoder);
    decoder = 0;
    audio.seek(position, origin);
    return position;
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
FVM_Result FVM_FLVPlayback::append(FVM_Context *context, const void *input, size_t count, bool final)
{
    if ((!input && count) || count > FVM_FLV_MAX_SOURCE - bytes.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count)
    {
        const size_t offset = bytes.size();
        const size_t end = offset + count;
        size_t capacity = FVM_FLV_HEADER_BYTES + FVM_FLV_BACK_LINK_BYTES;
        while (capacity < end)
        {
            capacity = capacity <= FVM_FLV_MAX_SOURCE / 2 ? capacity * 2 : FVM_FLV_MAX_SOURCE;
        }
        bytes.reserve(capacity);
        bytes.resize(end);
        std::memcpy(bytes.begin() + offset, input, count);
    }
    const unsigned char *body = bytes.begin();
    const size_t end = bytes.size();
    if (!parsed)
    {
        if (end < FVM_FLV_HEADER_BYTES)
        {
            return final ? FVM_INVALID_ARGUMENT : FVM_OK;
        }
        if (std::memcmp(body, "FLV", 3) || body[3] != FVM_FLV_VERSION)
        {
            return FVM_UNSUPPORTED;
        }
        const unsigned long offset = read_field(body + 5, 4);
        if (offset < FVM_FLV_HEADER_BYTES || offset > FVM_FLV_MAX_SOURCE - FVM_FLV_BACK_LINK_BYTES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (offset + FVM_FLV_BACK_LINK_BYTES > end)
        {
            return final ? FVM_INVALID_ARGUMENT : FVM_OK;
        }
        if (read_field(body + offset, FVM_FLV_BACK_LINK_BYTES))
        {
            return FVM_INVALID_ARGUMENT;
        }
        parsed = offset + FVM_FLV_BACK_LINK_BYTES;
    }

    FVM_ExecutionWorkScope work(context);
    const size_t overhead = FVM_FLV_TAG_HEADER_BYTES + FVM_FLV_BACK_LINK_BYTES;
    while (end - parsed >= overhead)
    {
        const unsigned char *tag = body + parsed;
        const size_t size = read_field(tag + 1, 3);
        if (size > end - parsed - overhead)
        {
            break;
        }
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        if (read_field(tag + 8, 3) ||
            read_field(tag + FVM_FLV_TAG_HEADER_BYTES + size, FVM_FLV_BACK_LINK_BYTES) !=
                FVM_FLV_TAG_HEADER_BYTES + size)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const unsigned kind = tag[0];
        const size_t payload = parsed + FVM_FLV_TAG_HEADER_BYTES;
        const unsigned long time = read_field(tag + 4, 3) | (static_cast<unsigned long>(tag[7]) << 24);
        FVM_Result result = FVM_OK;
        if (kind == FVM_FLV_TAG_VIDEO)
        {
            result = video(*this, body, payload, size, time);
        }
        else if (kind == FVM_FLV_TAG_AUDIO)
        {
            result = audio.append(context, body + payload, size, time);
            if (result == FVM_UNSUPPORTED)
            {
                result = FVM_OK;
            }
        }
        else if (kind == FVM_FLV_TAG_SCRIPT)
        {
            metadata(*this, body + payload, size);
        }
        else
        {
            result = FVM_UNSUPPORTED;
        }
        if (result != FVM_OK)
        {
            return result;
        }
        parsed += overhead + size;
    }
    if (final)
    {
        if (parsed != end)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!ready())
        {
            return FVM_UNSUPPORTED;
        }
        avc.final = true;
    }
    return FVM_OK;
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
FVM_Result FVM_FLVPlayback::advance(FVM_Context *context, double time_ms, bool &changed)
{
    changed = false;
    if (codec == FVM_FLV_AVC_CODEC && !frames.empty())
    {
        return advance_avc(context, time_ms, changed);
    }
    time_ms += origin;
    if (next >= frames.size() || frames[next].time > time_ms)
    {
        if (clear_frame)
        {
            pixels.clear();
            clear_frame = false;
            changed = true;
        }
        return FVM_OK;
    }
    clear_frame = false;
    if (!decoder)
    {
        const bool screen = codec == FVM_VIDEO_SCREEN || codec == FVM_VIDEO_SCREEN2;
        const FVM_Result result = fvm_video_decoder_create(codec, screen ? width : 0, screen ? height : 0,
            0, &decoder, adjustment);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_ExecutionWorkScope work(context);
    for (unsigned i = 0; i < FVM_FLV_FRAMES_PER_POLL && next < frames.size() && frames[next].time <= time_ms; ++i)
    {
        FVM_Result result = work.step();
        bool decoded = false;
        if (result == FVM_OK)
        {
            const FVM_FLVFrame &frame = frames[next];
            result = fvm_video_decoder_push(decoder, bytes.begin() + frame.offset, frame.size, decoded);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        changed = changed || decoded;
        if (decoded && decoded_frames < FVM_FLV_DECODED_FRAMES_MAX)
        {
            ++decoded_frames;
        }
        ++next;
    }
    if (!changed)
    {
        return FVM_OK;
    }
    FVM_Result result = fvm_video_decoder_extent(decoder, width, height);
    if (result == FVM_OK)
    {
        result = fvm_video_decoder_pixels(decoder, pixels);
    }
    return result;
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
bool FVM_FLVPlayback::playback_complete() const
{
    return codec == FVM_FLV_AVC_CODEC && !frames.empty() ?
        avc.drained && !avc.pending_picture : next == frames.size();
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
bool FVM_FLVPlayback::caught_up(double time_ms) const
{
    return codec == FVM_FLV_AVC_CODEC && !frames.empty() ? avc.caught_up :
        next == frames.size() || frames[next].time > origin + time_ms;
}

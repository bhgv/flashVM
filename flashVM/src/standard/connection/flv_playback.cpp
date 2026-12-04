/* Copyright (c) 2026 bhgv
 * EN: Parse FLV 1 framing and replay ScreenVideo tiles through the SWF decoder.
 * RU: Разбирать FLV 1 и воспроизводить блоки ScreenVideo через декодер SWF.
 */
#include "flv_playback.hpp"
#include "../../core/execution_work_scope.hpp"
#include <cstring>

#define FVM_FLV_VERSION 1U            /* Legacy FLV container version. */
#define FVM_FLV_HEADER_BYTES 9U       /* Signature, version, flags and data offset. */
#define FVM_FLV_BACK_LINK_BYTES 4U    /* Big-endian PreviousTagSize. */
#define FVM_FLV_TAG_HEADER_BYTES 11U  /* Type, size, timestamp and stream ID. */
#define FVM_FLV_TAG_AUDIO 8U          /* Audio record skipped in this playback profile. */
#define FVM_FLV_TAG_VIDEO 9U          /* Video record carrying an FLV codec selector. */
#define FVM_FLV_TAG_SCRIPT 18U        /* Metadata record skipped in this playback profile. */
#define FVM_FLV_CODEC_MASK 0x0fU      /* Low codec nibble in the media descriptor. */
#define FVM_FLV_FRAME_SHIFT 4U        /* High picture-type nibble. */
#define FVM_FLV_KEYFRAME 1U           /* Independently decodable picture. */
#define FVM_FLV_INTERFRAME 2U         /* Picture with references to prior pixels. */
#define FVM_FLV_DISPOSABLE 3U         /* Interframe marked disposable by the author. */
#define FVM_FLV_SCREEN_HEADER_BYTES 4U /* Packed ScreenVideo picture dimensions. */
#define FVM_FLV_SCREEN_EXTENT 0x0fffU /* Low twelve bits of a ScreenVideo size descriptor. */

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


/* EN: Validate a ScreenVideo tag, and append its borrowed range to the temporary index.
 * RU: Проверить запись ScreenVideo и добавить её диапазон во временный индекс. */
FVM_Result video(FVM_FLVPlayback &media, const unsigned char *body, size_t offset,
    size_t size, unsigned long timestamp, unsigned long &origin)
{
    if (size <= FVM_FLV_SCREEN_HEADER_BYTES || size - 1 > FVM_VIDEO_MAX_PACKET ||
        media.frames.size() >= FVM_FLV_MAX_FRAMES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned descriptor = body[offset++];
    if ((descriptor & FVM_FLV_CODEC_MASK) != FVM_VIDEO_SCREEN)
    {
        return FVM_UNSUPPORTED;
    }
    const unsigned kind = descriptor >> FVM_FLV_FRAME_SHIFT;
    if (kind < FVM_FLV_KEYFRAME || kind > FVM_FLV_DISPOSABLE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned width = read_field(body + offset, 2) & FVM_FLV_SCREEN_EXTENT;
    const unsigned height = read_field(body + offset + 2, 2) & FVM_FLV_SCREEN_EXTENT;
    const bool key = kind == FVM_FLV_KEYFRAME;
    if (media.frames.empty())
    {
        if (!key || !width || !height || width > FVM_VIDEO_MAX_EXTENT || height > FVM_VIDEO_MAX_EXTENT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        media.width = width;
        media.height = height;
        origin = timestamp;
    }
    else if (width != media.width || height != media.height || timestamp < origin ||
             timestamp - origin < media.frames.back().time)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_FLVFrame frame = {offset, size - 1, key ? media.frames.size() : media.frames.back().key,
        timestamp - origin};
    media.frames.push_back(frame);
    return FVM_OK;
}
}


/* EN: Start without source or decoder. / RU: Начать без источника и декодера. */
FVM_FLVPlayback::FVM_FLVPlayback() : decoder(0), next(0), parsed(0), origin(0), width(0), height(0)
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
    origin = 0;
    width = height = 0;
    fvm_detail::vector<unsigned char>().swap(bytes);
    fvm_detail::vector<FVM_FLVFrame>().swap(frames);
    fvm_detail::vector<unsigned char>().swap(pixels);
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
void FVM_FLVPlayback::seek(double time_ms)
{
    size_t begin = 0, end = frames.size();
    while (begin < end)
    {
        const size_t middle = begin + (end - begin) / 2;
        if (frames[middle].time <= time_ms)
        {
            begin = middle + 1;
        }
        else
        {
            end = middle;
        }
    }
    next = begin ? frames[begin - 1].key : 0;
    fvm_video_decoder_destroy(decoder);
    decoder = 0;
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
        if (kind == FVM_FLV_TAG_VIDEO)
        {
            const unsigned long time = read_field(tag + 4, 3) | (static_cast<unsigned long>(tag[7]) << 24);
            const FVM_Result result = video(*this, body, parsed + FVM_FLV_TAG_HEADER_BYTES, size, time, origin);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        else if (kind != FVM_FLV_TAG_AUDIO && kind != FVM_FLV_TAG_SCRIPT)
        {
            return FVM_UNSUPPORTED;
        }
        parsed += overhead + size;
    }
    if (final)
    {
        if (parsed != end)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (frames.empty())
        {
            return FVM_UNSUPPORTED;
        }
    }
    return FVM_OK;
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
FVM_Result FVM_FLVPlayback::advance(FVM_Context *context, double time_ms, bool &changed)
{
    changed = false;
    if (next >= frames.size() || frames[next].time > time_ms)
    {
        return FVM_OK;
    }
    if (!decoder)
    {
        const FVM_Result result = fvm_video_decoder_create(FVM_VIDEO_SCREEN, width, height, 0, &decoder);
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
        ++next;
    }
    return changed ? fvm_video_decoder_pixels(decoder, pixels) : FVM_OK;
}

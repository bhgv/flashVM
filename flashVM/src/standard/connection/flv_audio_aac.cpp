/* Copyright (c) 2026 bhgv
 * EN: Apply FLV AAC sequence records and access units to the owner-side audio timeline.
 * RU: Применять конфигурацию AAC и блоки звука FLV к шкале потока-владельца.
 */
#include "flv_audio.hpp"
#include "flv_audio_constants.h"
#include "../../multimedia/audio/flv_codec.hpp"
#include <cstring>


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::aac_packet(const unsigned char *data, size_t size, unsigned long timestamp, size_t budget)
{
#ifdef MEDIA
    if (!size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned kind = *data++;
    --size;
    if (kind == FVM_FLV_AUDIO_AAC_CONFIG)
    {
        FVM_FLVCodec *next = 0;
        const FVM_Result result = fvm_flv_aac_open(data, size, &next);
        if (result == FVM_UNSUPPORTED)
        {
            aac_unavailable_ = true;
            return FVM_OK;
        }
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_flv_codec_close(aac_);
        aac_ = next;
        return FVM_OK;
    }
    if (aac_unavailable_)
    {
        return FVM_OK;
    }
    if (kind != FVM_FLV_AUDIO_AAC_RAW || !aac_ || (channels_ && (format_ != FVM_FLV_AUDIO_AAC || timestamp < last_)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_MediaFrame frame;
    const FVM_Result decoded = fvm_flv_codec_decode(aac_, data, size, &frame);
    if (decoded != FVM_OK)
    {
        return decoded == FVM_NOT_FOUND ? FVM_OK : decoded;
    }
    if (!frame.samples || !frame.channels || !frame.sample_rate ||
        (channels_ && (rate_ != frame.sample_rate || channels_ != frame.channels)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned long base = channels_ ? first_ : timestamp;
    size_t start = 0;
    if (!tag_start(timestamp - base, frame.sample_rate, count(), budget / sizeof(short) / frame.channels, start))
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t skip = 0;
    const FVM_Result result = grow(start, frame.samples, frame.channels, budget, skip);
    if (result == FVM_OK)
    {
        if (skip < frame.samples)
        {
            const size_t stride = sizeof(short) * frame.channels;
            std::memcpy(pcm_.begin() + (start + skip) * frame.channels,
                        frame.data + skip * stride, (frame.samples - skip) * stride);
        }
        first_ = base;
        last_ = timestamp;
        rate_ = frame.sample_rate;
        channels_ = frame.channels;
        format_ = FVM_FLV_AUDIO_AAC;
    }
    return result;
#else
    (void)data;
    (void)size;
    (void)timestamp;
    (void)budget;
    return FVM_OK;
#endif
}

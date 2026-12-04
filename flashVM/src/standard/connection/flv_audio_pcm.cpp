/* Copyright (c) 2026 bhgv
 * EN: Convert counted FLV PCM and ADPCM tags using the native SWF audio decoder.
 * RU: Преобразовывать теги PCM и ADPCM из FLV штатным декодером звука SWF.
 */
#include "flv_audio.hpp"
#include "flv_audio_constants.h"
#include "../../core/execution_work_scope.hpp"
#include "../../swf/sound_pcm.hpp"
#include <climits>
#include <cstring>

namespace
{


/* EN: Count complete ADPCM frames in a nonempty FLV tag of size bytes and one or two channels.
 * The tag carries no explicit sample count, so count all complete codes, as the FLV demuxer does.
 * RU: Подсчитать полные кадры ADPCM в непустом теге FLV размера size с одним или двумя каналами.
 * Напрямую число отсчётов не задано. Учесть все полные коды, как при демультиплексировании FLV. */
FVM_Result adpcm_frames(const unsigned char *data, size_t size, unsigned channels, unsigned long &frames)
{
    if (size > static_cast<size_t>(-1) / FVM_SWF_SOUND_BYTE_BITS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned int shift = FVM_SWF_SOUND_BYTE_BITS - FVM_SWF_ADPCM_WIDTH_BITS;
    const size_t width = (data[0] >> shift) + FVM_SWF_ADPCM_MIN_WIDTH;
    const size_t initial = channels * (FVM_SWF_SOUND_BITS_16 + FVM_SWF_ADPCM_INDEX_BITS);
    const size_t step = channels * width;
    const size_t packet = initial + (FVM_SWF_ADPCM_BLOCK_FRAMES - 1) * step;
    const size_t bits = size * FVM_SWF_SOUND_BYTE_BITS - FVM_SWF_ADPCM_WIDTH_BITS;
    const size_t tail = bits % packet;
    if (tail < initial && tail > FVM_SWF_SOUND_BYTE_ROUNDING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t total = bits / packet * FVM_SWF_ADPCM_BLOCK_FRAMES +
        (tail >= initial ? 1 + (tail - initial) / step : 0);
    if (!total || total > ULONG_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    frames = static_cast<unsigned long>(total);
    return FVM_OK;
}
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::pcm_packet(const unsigned char *data, size_t size, unsigned descriptor, unsigned channels,
                                    size_t start, size_t budget, FVM_ExecutionWorkScope &work)
{
    const unsigned format = descriptor >> FVM_SWF_SOUND_FORMAT_SHIFT;
    FVM_SWFSoundInfo info;
    std::memset(&info, 0, sizeof(info));
    info.channels = channels;
    info.data = data;
    info.data_size = size;
    if (format == FVM_FLV_AUDIO_ADPCM)
    {
        info.format = FVM_SWF_SOUND_ADPCM;
        info.bits_per_sample = FVM_SWF_SOUND_BITS_16;
        const FVM_Result result = adpcm_frames(data, size, info.channels, info.sample_count);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else
    {
        info.format = format == FVM_FLV_AUDIO_PCM_LE ? FVM_SWF_SOUND_PCM_LE : FVM_SWF_SOUND_PCM_NATIVE;
        info.bits_per_sample = descriptor & FVM_SWF_SOUND_SIZE_MASK ? FVM_SWF_SOUND_BITS_16 : FVM_SWF_SOUND_BITS_8;
        const size_t unit = (info.bits_per_sample / FVM_SWF_SOUND_BYTE_BITS) * info.channels;
        if (size % unit || size / unit > ULONG_MAX)
        {
            return FVM_INVALID_ARGUMENT;
        }
        info.sample_count = static_cast<unsigned long>(size / unit);
    }
    return append_pcm(info, start, budget, work);
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::append_pcm(const FVM_SWFSoundInfo &info, size_t start, size_t budget,
                                   FVM_ExecutionWorkScope &work)
{
    size_t skip = 0;
    FVM_Result result = grow(start, info.sample_count, info.channels, budget, skip);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool adpcm = info.format == FVM_SWF_SOUND_ADPCM;
    if (adpcm)
    {
        for (size_t frame = 0; frame < info.sample_count; frame += FVM_FLV_AUDIO_WORK_BLOCK)
        {
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
        }
        const size_t take = info.sample_count - skip;
        size_t written = 0;
        short *destination = take ? pcm_.begin() + (start + skip) * info.channels : 0;
        return fvm_swf_sound_decode_pcm(info, static_cast<unsigned long>(skip), take, destination,
                                       take * info.channels, &written);
    }
    for (size_t frame = skip; frame < info.sample_count; )
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t left = info.sample_count - frame;
        const size_t take = left < FVM_FLV_AUDIO_WORK_BLOCK ? left : FVM_FLV_AUDIO_WORK_BLOCK;
        size_t written = 0;
        result = fvm_swf_sound_decode_pcm(info, static_cast<unsigned long>(frame), take,
            pcm_.begin() + (start + frame) * info.channels, take * info.channels, &written);
        if (result != FVM_OK)
        {
            return result;
        }
        frame += take;
    }
    return FVM_OK;
}

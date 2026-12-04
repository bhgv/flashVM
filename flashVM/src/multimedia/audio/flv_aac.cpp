/* Copyright (c) 2026 bhgv
 * EN: Decode FLV AAC on Linux, Windows, macOS and Android when built with FFmpeg.
 * RU: Декодирование AAC из FLV в Linux, Windows, macOS и Android со сборкой FFmpeg.
 */
#include "flv_aac.hpp"
#include "../common/ffmpeg.hpp"
#include "flv_aac_constants.h"
#include <cstring>
#include <new>

#ifdef MEDIA
#include <cerrno>


/* EN: Hold FFmpeg frame conversion state without owning a network demuxer.
 * RU: Владеть состоянием преобразования FFmpeg без сетевого демультиплексора. */
struct FVM_FLVAACDecoder
{
    FVM_FFmpegStream state; /* Allocations are compatible with the standard FFmpeg release path. */
};


/* EN: Translate a codec error into VM status, preserving allocation failures.
 * RU: Преобразовать ошибку кодека, сохраняя различие для ошибки выделения памяти. */
static FVM_Result aac_error(int code)
{
    return code == AVERROR(ENOMEM) ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
}
#endif


/* EN/RU: See flv_aac.hpp. / См. flv_aac.hpp. */
FVM_Result fvm_flv_aac_open(const unsigned char *config, size_t count, FVM_FLVAACDecoder **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
#ifdef MEDIA
    if (!config || count < FVM_FLV_AAC_MIN_CONFIG || count > FVM_FLV_AAC_MAX_CONFIG)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const AVCodec *codec = avcodec_find_decoder(AV_CODEC_ID_AAC);
    if (!codec)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_FLVAACDecoder *decoder = new (std::nothrow) FVM_FLVAACDecoder;
    if (!decoder)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_FFmpegStream &state = decoder->state;
    std::memset(&state, 0, sizeof(state));
    state.codec = avcodec_alloc_context3(codec);
    state.packet = av_packet_alloc();
    state.frame = av_frame_alloc();
    if (!state.codec || !state.packet || !state.frame)
    {
        fvm_flv_aac_close(decoder);
        return FVM_OUT_OF_MEMORY;
    }
    state.codec->thread_count = 1;
    state.codec->max_samples = FVM_FLV_AAC_MAX_SAMPLES * FVM_FLV_AAC_MAX_CHANNELS;
    state.codec->extradata = static_cast<unsigned char *>(av_mallocz(count + AV_INPUT_BUFFER_PADDING_SIZE));
    if (!state.codec->extradata)
    {
        fvm_flv_aac_close(decoder);
        return FVM_OUT_OF_MEMORY;
    }
    std::memcpy(state.codec->extradata, config, count);
    state.codec->extradata_size = static_cast<int>(count);
    const int opened = avcodec_open2(state.codec, codec, 0);
    if (opened < 0)
    {
        fvm_flv_aac_close(decoder);
        return aac_error(opened);
    }
    *out = decoder;
    return FVM_OK;
#else
    (void)config;
    (void)count;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See flv_aac.hpp. / См. flv_aac.hpp. */
FVM_Result fvm_flv_aac_decode(FVM_FLVAACDecoder *decoder, const unsigned char *data, size_t count,
                             FVM_MediaFrame *out)
{
#ifdef MEDIA
    if (!decoder || !data || !count || count > FVM_FLV_AAC_MAX_PACKET || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FFmpegStream &state = decoder->state;
    int result = av_new_packet(state.packet, static_cast<int>(count));
    if (result < 0)
    {
        return aac_error(result);
    }
    std::memcpy(state.packet->data, data, count);
    result = avcodec_send_packet(state.codec, state.packet);
    av_packet_unref(state.packet);
    if (result < 0)
    {
        return aac_error(result);
    }
    result = avcodec_receive_frame(state.codec, state.frame);
    if (result == AVERROR(EAGAIN))
    {
        return FVM_NOT_FOUND;
    }
    if (result < 0)
    {
        return aac_error(result);
    }
    if (state.frame->nb_samples > FVM_FLV_AAC_MAX_SAMPLES ||
        state.frame->ch_layout.nb_channels > FVM_FLV_AAC_MAX_CHANNELS)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result converted = fvm_ffmpeg_audio_convert(&state, out);
    if (converted != FVM_OK)
    {
        return converted;
    }
    result = avcodec_receive_frame(state.codec, state.frame);
    return result == AVERROR(EAGAIN) ? FVM_OK : FVM_INVALID_ARGUMENT;
#else
    (void)decoder;
    (void)data;
    (void)count;
    (void)out;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See flv_aac.hpp. / См. flv_aac.hpp. */
void fvm_flv_aac_close(FVM_FLVAACDecoder *decoder)
{
#ifdef MEDIA
    if (decoder)
    {
        FVM_FFmpegStream &state = decoder->state;
        av_frame_free(&state.frame);
        av_packet_free(&state.packet);
        avcodec_free_context(&state.codec);
        av_free(state.buffer);
        delete decoder;
    }
#else
    (void)decoder;
#endif
}

/* Copyright (c) 2026 bhgv
 * EN: Decode FLV AAC and Nellymoser on Linux, Windows, macOS and Android with FFmpeg.
 * RU: Декодировать AAC и Nellymoser из FLV в Linux, Windows, macOS и Android с FFmpeg.
 */
#include "flv_codec.hpp"
#include "../common/ffmpeg.hpp"
#include "flv_codec_constants.h"
#include <cstring>
#include <new>

#ifdef MEDIA
#include <cerrno>


/* EN: Own FFmpeg packet conversion state without owning a network demuxer.
 * RU: Владеть состоянием преобразования FFmpeg без сетевого демультиплексора. */
struct FVM_FLVCodec
{
    FVM_FFmpegStream state; /* Allocations are compatible with the standard FFmpeg release path. */
    size_t packet_limit;    /* Maximum counted encoded bytes in one FLV tag. */
    int frame_limit;        /* Maximum decoded sample frames per tag. */
};


/* EN: Translate a codec error into VM status, preserving allocation failures.
 * RU: Преобразовать ошибку кодека, сохраняя различие для ошибки выделения памяти. */
static FVM_Result codec_error(int code)
{
    return code == AVERROR(ENOMEM) ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
}


/* EN: Allocate and open codec id with bounded encoded and decoded sizes.
 * Copy config_count bytes from config for AAC, or use rate for mono Nellymoser;
 * on success out receives ownership. Failures leave *out unchanged.
 * RU: Выделить и открыть кодек id с ограничениями на вход и выход.
 * Для AAC скопировать config_count байтов config, для Nellymoser задать rate
 * и моно. При успехе out получает владение, при ошибке *out не меняется. */
static FVM_Result open_codec(AVCodecID id, size_t packet_limit, int frame_limit,
                             const unsigned char *config, size_t config_count,
                             unsigned int rate, FVM_FLVCodec **out)
{
    const AVCodec *codec = avcodec_find_decoder(id);
    if (!codec)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_FLVCodec *decoder = new (std::nothrow) FVM_FLVCodec;
    if (!decoder)
    {
        return FVM_OUT_OF_MEMORY;
    }
    decoder->packet_limit = packet_limit;
    decoder->frame_limit = frame_limit;
    FVM_FFmpegStream &state = decoder->state;
    std::memset(&state, 0, sizeof(state));
    state.codec = avcodec_alloc_context3(codec);
    state.packet = av_packet_alloc();
    state.frame = av_frame_alloc();
    if (!state.codec || !state.packet || !state.frame)
    {
        fvm_flv_codec_close(decoder);
        return FVM_OUT_OF_MEMORY;
    }
    state.codec->thread_count = 1;
    state.codec->max_samples = frame_limit * FVM_FLV_CODEC_MAX_CHANNELS;
    if (config_count)
    {
        state.codec->extradata = static_cast<unsigned char *>(av_mallocz(config_count + AV_INPUT_BUFFER_PADDING_SIZE));
        if (!state.codec->extradata)
        {
            fvm_flv_codec_close(decoder);
            return FVM_OUT_OF_MEMORY;
        }
        std::memcpy(state.codec->extradata, config, config_count);
        state.codec->extradata_size = static_cast<int>(config_count);
    }
    else
    {
        state.codec->sample_rate = static_cast<int>(rate);
        av_channel_layout_default(&state.codec->ch_layout, 1);
    }
    const int opened = avcodec_open2(state.codec, codec, 0);
    if (opened < 0)
    {
        fvm_flv_codec_close(decoder);
        return codec_error(opened);
    }
    *out = decoder;
    return FVM_OK;
}
#endif


/* EN/RU: See flv_codec.hpp. / См. flv_codec.hpp. */
FVM_Result fvm_flv_aac_open(const unsigned char *config, size_t count, FVM_FLVCodec **out)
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
    return open_codec(AV_CODEC_ID_AAC, FVM_FLV_AAC_MAX_PACKET, FVM_FLV_AAC_MAX_SAMPLES, config, count, 0, out);
#else
    (void)config;
    (void)count;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See flv_codec.hpp. / См. flv_codec.hpp. */
FVM_Result fvm_flv_nellymoser_open(unsigned int rate, FVM_FLVCodec **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
#ifdef MEDIA
    return open_codec(AV_CODEC_ID_NELLYMOSER, FVM_FLV_NELLYMOSER_MAX_PACKET,
                      FVM_FLV_NELLYMOSER_MAX_FRAMES, 0, 0, rate, out);
#else
    (void)rate;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See flv_codec.hpp. / См. flv_codec.hpp. */
FVM_Result fvm_flv_codec_decode(FVM_FLVCodec *decoder, const unsigned char *data, size_t count,
                               FVM_MediaFrame *out)
{
#ifdef MEDIA
    if (!decoder || !data || !count || count > decoder->packet_limit || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FFmpegStream &state = decoder->state;
    int result = av_new_packet(state.packet, static_cast<int>(count));
    if (result < 0)
    {
        return codec_error(result);
    }
    std::memcpy(state.packet->data, data, count);
    result = avcodec_send_packet(state.codec, state.packet);
    av_packet_unref(state.packet);
    if (result < 0)
    {
        return codec_error(result);
    }
    result = avcodec_receive_frame(state.codec, state.frame);
    if (result == AVERROR(EAGAIN))
    {
        return FVM_NOT_FOUND;
    }
    if (result < 0)
    {
        return codec_error(result);
    }
    if (state.frame->nb_samples > decoder->frame_limit ||
        state.frame->ch_layout.nb_channels > FVM_FLV_CODEC_MAX_CHANNELS)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Result converted = fvm_ffmpeg_audio_convert(&state, out);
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


/* EN/RU: See flv_codec.hpp. / См. flv_codec.hpp. */
void fvm_flv_codec_close(FVM_FLVCodec *decoder)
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

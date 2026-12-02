/* Copyright (c) 2026 bhgv
 * EN: Decode the native packets of embedded SWF video in timeline order.
 * RU: Декодирование встроенных видеопакетов в порядке кадров шкалы SWF.
 */
#include "../../swf/video.hpp"
#include "../common/ffmpeg.hpp"
#include <cstring>
#include <new>

#ifdef MEDIA
struct FVM_VideoDecoder
{
    AVCodecContext *codec; /* Own a single in-order decoder. */
    AVPacket *packet;      /* Own input padded for libavcodec. */
    AVFrame *frame;        /* Receive temporary decode results from libavcodec. */
    AVFrame *picture;      /* Retain the latest complete output across skipped frames. */
    SwsContext *scaler;    /* Convert decoder formats to straight RGBA. */
    unsigned char *buffer; /* Reuse aligned conversion rows. */
    unsigned int capacity; /* Number of bytes in the reusable conversion storage. */
    int width, height;    /* Visible dimensions, excluding codec padding. */


    /* EN: Make the decoder safe to destroy at any construction step.
     * RU: Разрешить освобождение декодера на любом этапе создания. */
    FVM_VideoDecoder(int w, int h) : codec(0), packet(0), frame(0), picture(0), scaler(0), buffer(0), capacity(0), width(w), height(h)
    {
    }
};

namespace
{


/* EN: Resolve SWF codec selectors without an FLV demuxer.
 * RU: Сопоставить идентификаторы кодеков SWF без демультиплексора FLV. */
AVCodecID codec_id(unsigned codec)
{
    switch (codec)
    {
    case FVM_VIDEO_SORENSON: return AV_CODEC_ID_FLV1;
    case FVM_VIDEO_SCREEN: return AV_CODEC_ID_FLASHSV;
    case FVM_VIDEO_VP6: return AV_CODEC_ID_VP6F;
    case FVM_VIDEO_VP6_ALPHA: return AV_CODEC_ID_VP6A;
    case FVM_VIDEO_SCREEN2: return AV_CODEC_ID_FLASHSV2;
    default: return AV_CODEC_ID_NONE;
    }
}


/* EN: Normalize the alpha-plane offset expected by the native VP6 alpha decoder.
 * RU: Привести смещение альфа-канала к порядку байтов декодера VP6. */
bool alpha_offset(unsigned char *packet, size_t size)
{
    if (size <= 4)
    {
        return false;
    }
    const size_t big = ((size_t)packet[0] << 16) | ((size_t)packet[1] << 8) | packet[2];
    if (big && big < size - 3)
    {
        return true;
    }
    const size_t little = ((size_t)packet[2] << 16) | ((size_t)packet[1] << 8) | packet[0];
    if (!little || little >= size - 3)
    {
        return false;
    }
    const unsigned char first = packet[0];
    packet[0] = packet[2];
    packet[2] = first;
    return true;
}


}

/* EN/RU: See video.hpp. / См. video.hpp. */
FVM_Result fvm_video_decoder_pixels(FVM_VideoDecoder *decoder, fvm_detail::vector<unsigned char> &out)
{
    const AVFrame *frame = decoder->picture;
    const int width = decoder->width, height = decoder->height;
    if (frame->width < width || frame->height < height || frame->width - width > 15 || frame->height - height > 15)
    {
        return FVM_INVALID_ARGUMENT;
    }
    decoder->scaler = sws_getCachedContext(decoder->scaler, frame->width, frame->height,
        (AVPixelFormat)frame->format, frame->width, frame->height, AV_PIX_FMT_RGBA, SWS_BILINEAR, 0, 0, 0);
    if (!decoder->scaler)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const int size = av_image_get_buffer_size(AV_PIX_FMT_RGBA, frame->width, frame->height, 32);
    if (size <= 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    av_fast_malloc(&decoder->buffer, &decoder->capacity, (size_t)size);
    if (!decoder->buffer)
    {
        return FVM_OUT_OF_MEMORY;
    }
    unsigned char *planes[4] = {0, 0, 0, 0};
    int strides[4] = {0, 0, 0, 0};
    if (av_image_fill_arrays(planes, strides, decoder->buffer, AV_PIX_FMT_RGBA, frame->width, frame->height, 32) < 0 ||
        sws_scale(decoder->scaler, frame->data, frame->linesize, 0, frame->height, planes, strides) != frame->height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t row = (size_t)width * 4;
    out.resize(row * height);
    for (int y = 0; y < height; ++y)
    {
        std::memcpy(out.begin() + row * y, planes[0] + (size_t)strides[0] * y, row);
    }
    return FVM_OK;
}


/* EN/RU: See video.hpp. / См. video.hpp. */
bool fvm_video_decoder_has(unsigned codec)
{
    return avcodec_find_decoder(codec_id(codec)) != 0;
}


/* EN/RU: See video.hpp. / См. video.hpp. */
void fvm_video_decoder_destroy(FVM_VideoDecoder *decoder)
{
    if (decoder)
    {
        sws_freeContext(decoder->scaler);
        av_freep(&decoder->buffer);
        av_frame_free(&decoder->picture);
        av_frame_free(&decoder->frame);
        av_packet_free(&decoder->packet);
        avcodec_free_context(&decoder->codec);
        delete decoder;
    }
}


/* EN/RU: See video.hpp. / См. video.hpp. */
FVM_Result fvm_video_decoder_create(unsigned codec, unsigned width, unsigned height, unsigned deblocking,
    FVM_VideoDecoder **out)
{
    const AVCodec *implementation = avcodec_find_decoder(codec_id(codec));
    if (!implementation)
    {
        return FVM_UNSUPPORTED;
    }
    if (!width || !height || width > FVM_VIDEO_MAX_EXTENT || height > FVM_VIDEO_MAX_EXTENT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_VideoDecoder *decoder = new (std::nothrow) FVM_VideoDecoder((int)width, (int)height);
    if (!decoder)
    {
        return FVM_OUT_OF_MEMORY;
    }
    decoder->codec = avcodec_alloc_context3(implementation);
    decoder->packet = av_packet_alloc();
    decoder->frame = av_frame_alloc();
    decoder->picture = av_frame_alloc();
    if (!decoder->codec || !decoder->packet || !decoder->frame || !decoder->picture)
    {
        fvm_video_decoder_destroy(decoder);
        return FVM_OUT_OF_MEMORY;
    }
    AVCodecContext *context = decoder->codec;
    context->width = (int)width;
    context->height = (int)height;
    context->max_pixels = (FVM_VIDEO_MAX_EXTENT + 64L) * (FVM_VIDEO_MAX_EXTENT + 64L);
    /* Each SWF packet advances a picture without frame-thread delay. */
    context->thread_count = 1;
    if (deblocking == 1)
    {
        context->skip_loop_filter = AVDISCARD_ALL;
    }
    const int opened = avcodec_open2(context, implementation, 0);
    if (opened < 0)
    {
        fvm_video_decoder_destroy(decoder);
        return opened == AVERROR(ENOMEM) ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
    }
    *out = decoder;
    return FVM_OK;
}


/* EN/RU: See video.hpp. / См. video.hpp. */
FVM_Result fvm_video_decoder_push(FVM_VideoDecoder *decoder, const unsigned char *packet, size_t size, bool &decoded)
{
    if (!decoder || !packet || !size || size > FVM_VIDEO_MAX_PACKET)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (av_new_packet(decoder->packet, (int)size) < 0)
    {
        return FVM_OUT_OF_MEMORY;
    }
    std::memcpy(decoder->packet->data, packet, size);
    const bool valid = decoder->codec->codec_id != AV_CODEC_ID_VP6A || alpha_offset(decoder->packet->data, size);
    const int sent = valid ? avcodec_send_packet(decoder->codec, decoder->packet) : AVERROR_INVALIDDATA;
    av_packet_unref(decoder->packet);
    const int received = sent < 0 ? sent : avcodec_receive_frame(decoder->codec, decoder->frame);
    if (received == AVERROR(EAGAIN) && sent >= 0)
    {
        return FVM_OK;
    }
    if (received < 0)
    {
        return received == AVERROR(ENOMEM) ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
    }
    av_frame_unref(decoder->picture);
    av_frame_move_ref(decoder->picture, decoder->frame);
    decoded = true;
    return FVM_OK;
}
#else
/* EN: Core builds report unavailable video explicitly. / RU: Базовая сборка сообщает об отсутствии видео. */
bool fvm_video_decoder_has(unsigned) { return false; }
void fvm_video_decoder_destroy(FVM_VideoDecoder *) { }
FVM_Result fvm_video_decoder_create(unsigned, unsigned, unsigned, unsigned, FVM_VideoDecoder **)
{
    return FVM_UNSUPPORTED;
}
FVM_Result fvm_video_decoder_push(FVM_VideoDecoder *, const unsigned char *, size_t, bool &)
{
    return FVM_UNSUPPORTED;
}
FVM_Result fvm_video_decoder_pixels(FVM_VideoDecoder *, fvm_detail::vector<unsigned char> &)
{
    return FVM_UNSUPPORTED;
}
#endif

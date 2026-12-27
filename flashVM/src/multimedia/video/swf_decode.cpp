/* Copyright (c) 2026 bhgv
 * EN: Decode the native packets of embedded SWF video in timeline order.
 * RU: Декодирование встроенных видеопакетов в порядке кадров шкалы SWF.
 */
#include "swf_backends.hpp" /* Use the common private codec interface. */
#include "swf_screen2.h" /* EN: Packet key classification. RU: Классификация ключевого кадра. */
#include "../common/ffmpeg.hpp" /* Import the optional FFmpeg SDK types and helpers. */
#include <cstring> /* Copy compressed packets and converted pixels. */
#include <new> /* Use nonthrowing allocation for native handles. */

#ifdef MEDIA /* Compile the real FFmpeg bridge in a MEDIA build. */
struct FVM_FFmpegVideo /* Define the per-instance decoder handle. */
{ /* Begin the layout of the owned decoder state. */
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
    FVM_FFmpegVideo(int w, int h) : codec(0), packet(0), frame(0), picture(0), scaler(0), buffer(0), capacity(0), width(w), height(h) /* Initialize the visible extent and null FFmpeg handles. */
    { /* Begin the native operation. */
    } /* End the native operation. */
}; /* End the layout of the owned decoder state. */

namespace /* Keep the parsing helpers local to this translation unit. */
{ /* Begin the local decoder helpers. */

const unsigned AVCSelector = 0x100U; /* Private AVC selector, not a SWF or FLV wire value. */
const unsigned ChannelMax = 255; /* Largest value in an eight-bit RGBA channel. */
const size_t AlphaChannel = 3;    /* Index of alpha after the three RGB channels. */


/* EN: Convert premultiplied VP6A color to the straight RGBA stored by the renderer.
 * RU: Преобразовать предумноженный цвет VP6A в прямой RGBA, который хранит растеризатор. */
void straight_alpha(fvm_detail::vector<unsigned char> &pixels)
{
    for (size_t offset = 0; offset < pixels.size(); offset += FVM_MEDIA_RGBA_BYTES_PER_PIXEL)
    {
        const unsigned alpha = pixels[offset + AlphaChannel];
        for (size_t channel = 0; channel < AlphaChannel; ++channel)
        {
            unsigned char &color = pixels[offset + channel];
            const unsigned straight = alpha ? (color * ChannelMax + alpha / 2) / alpha : 0;
            color = static_cast<unsigned char>(straight > ChannelMax ? ChannelMax : straight);
        }
    }
}


/* EN: Resolve SWF codec selectors without an FLV demuxer.
 * RU: Сопоставить идентификаторы кодеков SWF без демультиплексора FLV. */
AVCodecID codec_id(unsigned codec) /* Read the codec selector in the SWF definition. */
{ /* Begin the native operation. */
    switch (codec) /* Translate SWF selectors to FFmpeg decoder IDs. */
    { /* Begin the codec selector mapping. */
    case FVM_VIDEO_SORENSON: return AV_CODEC_ID_FLV1; /* Sorenson Spark uses the FLV H.263 decoder. */
    case FVM_VIDEO_SCREEN: return AV_CODEC_ID_FLASHSV; /* Map the first ScreenVideo codec ID. */
    case FVM_VIDEO_VP6: return AV_CODEC_ID_VP6F; /* Use the Flash packet profile of VP6. */
    case FVM_VIDEO_VP6_ALPHA: return AV_CODEC_ID_VP6A; /* Use the VP6 decoder that returns a separate alpha plane. */
    case FVM_VIDEO_SCREEN2: return AV_CODEC_ID_FLASHSV2; /* Select the second ScreenVideo decoder. */
    case AVCSelector: return AV_CODEC_ID_H264; /* Only the private timed AVC constructor uses this. */
    default: return AV_CODEC_ID_NONE; /* Reject selectors without an FFmpeg mapping. */
    } /* End the codec selector mapping. */
} /* End the native operation. */


/* EN: Normalize the alpha-plane offset expected by the native VP6 alpha decoder.
 * RU: Привести смещение альфа-канала к порядку байтов декодера VP6. */
bool alpha_offset(unsigned char *packet, size_t size) /* Inspect the copied alpha-plane packet, which is writable. */
{ /* Begin the native operation. */
    if (size <= 4) /* Require room for the offset and both image streams. */
    { /* Begin the conditional operation. */
        return false; /* Reject the invalid or unavailable input. */
    } /* End the conditional operation. */
    const size_t big = ((size_t)packet[0] << 16) | ((size_t)packet[1] << 8) | packet[2]; /* Read the standard high-byte-first offset. */
    if (big && big < size - 3) /* Accept an in-range offset in the standard packet layout. */
    { /* Begin the conditional operation. */
        return true; /* Keep or publish a usable alpha-plane offset. */
    } /* End the conditional operation. */
    const size_t little = ((size_t)packet[2] << 16) | ((size_t)packet[1] << 8) | packet[0]; /* Try the alternate little-endian Flash muxer layout. */
    if (!little || little >= size - 3) /* Reject an offset outside both coded planes. */
    { /* Begin the conditional operation. */
        return false; /* Reject the invalid or unavailable input. */
    } /* End the conditional operation. */
    const unsigned char first = packet[0]; /* Save the high byte before normalizing the alternate layout. */
    packet[0] = packet[2]; /* Write the high byte in the position FFmpeg reads. */
    packet[2] = first; /* Store the original first byte as the low byte. */
    return true; /* Keep or publish a usable alpha-plane offset. */
} /* End the native operation. */


} /* End the local decoder helpers. */

/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_ffmpeg_video_extent(FVM_FFmpegVideo *decoder, unsigned &w, unsigned &h)
{
    const AVFrame *frame = decoder->picture;
    const int width = decoder->width ? decoder->width : frame->width;
    const int height = decoder->height ? decoder->height : frame->height;
    if (width <= 0 || height <= 0 || width > static_cast<int>(FVM_VIDEO_MAX_EXTENT) ||
        height > static_cast<int>(FVM_VIDEO_MAX_EXTENT) || frame->width < width ||
        frame->height < height || frame->width - width > 15 || frame->height - height > 15)
    {
        return FVM_INVALID_ARGUMENT;
    }
    w = static_cast<unsigned>(width);
    h = static_cast<unsigned>(height);
    return FVM_OK;
}


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_ffmpeg_video_pixels(FVM_FFmpegVideo *decoder, fvm_detail::vector<unsigned char> &out)
{
    unsigned width = 0, height = 0;
    const FVM_Result extent = fvm_ffmpeg_video_extent(decoder, width, height);
    if (extent != FVM_OK)
    {
        return extent;
    }
    const AVFrame *frame = decoder->picture;
    decoder->scaler = sws_getCachedContext(decoder->scaler, frame->width, frame->height, /* Reuse the conversion context if the decoded format is unchanged. */
        (AVPixelFormat)frame->format, frame->width, frame->height, AV_PIX_FMT_RGBA, SWS_BILINEAR, 0, 0, 0); /* Request converted RGBA at the decoded image size. */
    if (!decoder->scaler) /* Check that conversion setup succeeded. */
    { /* Begin the conditional operation. */
        return FVM_OUT_OF_MEMORY; /* Return an allocation failure to the owner. */
    } /* End the conditional operation. */
    const int size = av_image_get_buffer_size(AV_PIX_FMT_RGBA, frame->width, frame->height, 32); /* Ask FFmpeg for the aligned conversion storage size. */
    if (size <= 0) /* Reject a nonrepresentable converted frame extent. */
    { /* Begin the conditional operation. */
        return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
    } /* End the conditional operation. */
    av_fast_malloc(&decoder->buffer, &decoder->capacity, (size_t)size); /* Ensure the temporary conversion storage is large enough. */
    if (!decoder->buffer) /* Detect failure to reserve the conversion buffer. */
    { /* Begin the conditional operation. */
        return FVM_OUT_OF_MEMORY; /* Return an allocation failure to the owner. */
    } /* End the conditional operation. */
    unsigned char *planes[4] = {0, 0, 0, 0}; /* Prepare FFmpeg's output plane table. */
    int strides[4] = {0, 0, 0, 0}; /* Prepare FFmpeg's output row strides. */
    if (av_image_fill_arrays(planes, strides, decoder->buffer, AV_PIX_FMT_RGBA, frame->width, frame->height, 32) < 0 || /* Bind the packed RGBA plane to the aligned storage. */
        sws_scale(decoder->scaler, frame->data, frame->linesize, 0, frame->height, planes, strides) != frame->height) /* Convert the full picture and verify the number of produced rows. */
    { /* Begin the native operation. */
        return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
    } /* End the native operation. */
    const size_t row = (size_t)width * 4; /* Copy just the visible, unpadded width in each row. */
    out.resize(row * height); /* Size the target as tightly packed RGBA. */
    for (unsigned y = 0; y < height; ++y) /* Copy each visible row without retaining FFmpeg stride padding. */
    { /* Begin the bounded iteration. */
        std::memcpy(out.begin() + row * y, planes[0] + (size_t)strides[0] * y, row); /* Use the converter's pitch for the input and the visible pitch for output. */
    } /* End the bounded iteration. */
    if (decoder->codec->codec_id == AV_CODEC_ID_VP6A)
    {
        straight_alpha(out);
    }
    return FVM_OK; /* Return success for this native operation. */
} /* End the native operation. */


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
bool fvm_ffmpeg_video_has(unsigned codec) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    return codec != AVCSelector && avcodec_find_decoder(codec_id(codec)) != 0; /* Check the decoders present in the selected SDK. */
} /* End the native operation. */


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
void fvm_ffmpeg_video_destroy(FVM_FFmpegVideo *decoder) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    if (decoder) /* Permit disposal of a null backend owner. */
    { /* Begin the conditional operation. */
        sws_freeContext(decoder->scaler); /* Release the format conversion context. */
        av_freep(&decoder->buffer); /* Free the aligned RGBA staging buffer. */
        av_frame_free(&decoder->picture); /* Release the retained output picture. */
        av_frame_free(&decoder->frame); /* Release temporary decoder output. */
        av_packet_free(&decoder->packet); /* Release compressed input storage. */
        avcodec_free_context(&decoder->codec); /* Close the codec and release its decode history. */
        delete decoder; /* Release the owned decoder state. */
    } /* End the conditional operation. */
} /* End the native operation. */


/* EN: Open a shared codec with either VP6 crop or a counted AVC configuration.
 * RU: Открыть общий кодек либо с обрезкой VP6, либо со счётной конфигурацией AVC. */
static FVM_Result create_codec(unsigned codec, unsigned width, unsigned height, unsigned deblocking,
    FVM_FFmpegVideo **out, unsigned adjustment, const unsigned char *config, size_t config_size)
{ /* Begin the native operation. */
    const AVCodec *implementation = avcodec_find_decoder(codec_id(codec)); /* Resolve the requested SDK decoder. */
    if (!implementation) /* Detect a codec excluded by the supplied static SDK. */
    { /* Begin the conditional operation. */
        return FVM_UNSUPPORTED; /* Report that this backend cannot perform the operation. */
    } /* End the conditional operation. */
    if ((width == 0) != (height == 0) || width > FVM_VIDEO_MAX_EXTENT || height > FVM_VIDEO_MAX_EXTENT ||
        adjustment > 0xffU || (codec == AVCSelector && (!config || !config_size || config_size > FVM_VIDEO_MAX_PACKET)))
    { /* Begin the conditional operation. */
        return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
    } /* End the conditional operation. */
    FVM_FFmpegVideo *decoder = new (std::nothrow) FVM_FFmpegVideo((int)width, (int)height); /* Allocate the backend owner with empty resource pointers. */
    if (!decoder) /* Stop when the decoder owner could not be allocated. */
    { /* Begin the conditional operation. */
        return FVM_OUT_OF_MEMORY; /* Return an allocation failure to the owner. */
    } /* End the conditional operation. */
    decoder->codec = avcodec_alloc_context3(implementation); /* Create the codec context for the selected implementation. */
    decoder->packet = av_packet_alloc(); /* Allocate reusable encoded-packet storage. */
    decoder->frame = av_frame_alloc(); /* Allocate the next output frame slot. */
    decoder->picture = av_frame_alloc(); /* Allocate a slot retaining the latest complete output. */
    if (!decoder->codec || !decoder->packet || !decoder->frame || !decoder->picture) /* Clean up collectively when any FFmpeg allocation fails. */
    { /* Begin the conditional operation. */
        fvm_ffmpeg_video_destroy(decoder); /* Release an incompletely initialized FFmpeg backend. */
        return FVM_OUT_OF_MEMORY; /* Return an allocation failure to the owner. */
    } /* End the conditional operation. */
    AVCodecContext *context = decoder->codec; /* Set the remaining codec options on the opened owner. */
    context->width = (int)width; /* Provide the authored width to decoders that need it. */
    context->height = (int)height; /* Provide the authored height to decoders that need it. */
    if (adjustment && (codec == FVM_VIDEO_VP6 || codec == FVM_VIDEO_VP6_ALPHA))
    {
        context->extradata = static_cast<unsigned char *>(av_mallocz(1 + AV_INPUT_BUFFER_PADDING_SIZE));
        if (!context->extradata)
        {
            fvm_ffmpeg_video_destroy(decoder);
            return FVM_OUT_OF_MEMORY;
        }
        context->extradata[0] = static_cast<unsigned char>(adjustment);
        context->extradata_size = 1;
    }
    if (codec == AVCSelector)
    {
        context->extradata = static_cast<unsigned char *>(av_mallocz(config_size + AV_INPUT_BUFFER_PADDING_SIZE));
        if (!context->extradata)
        {
            fvm_ffmpeg_video_destroy(decoder);
            return FVM_OUT_OF_MEMORY;
        }
        std::memcpy(context->extradata, config, config_size);
        context->extradata_size = static_cast<int>(config_size);
        context->pkt_timebase.num = 1;
        context->pkt_timebase.den = 1000;
    }
    context->max_pixels = (FVM_VIDEO_MAX_EXTENT + 64L) * (FVM_VIDEO_MAX_EXTENT + 64L); /* Cap coded dimensions while permitting codec padding. */
    /* Each SWF packet advances a picture without frame-thread delay. */
    context->thread_count = 1; /* Decode packets in order without frame-thread delay. */
    fvm_ffmpeg_video_deblocking(decoder, deblocking); /* Set the authored or script-supplied loop-filter preference. */
    const int opened = avcodec_open2(context, implementation, 0); /* Initialize the native codec with the resolved options. */
    if (opened < 0) /* Handle a decoder-open failure before transferring ownership. */
    { /* Begin the conditional operation. */
        fvm_ffmpeg_video_destroy(decoder); /* Release an incompletely initialized FFmpeg backend. */
        return opened == AVERROR(ENOMEM) ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT; /* Distinguish SDK allocation failure from invalid codec setup. */
    } /* End the conditional operation. */
    *out = decoder; /* Transfer ownership of the opened decoder. */
    return FVM_OK; /* Return success for this native operation. */
} /* End the native operation. */


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_ffmpeg_video_create(unsigned codec, unsigned width, unsigned height, unsigned deblocking,
    FVM_FFmpegVideo **out, unsigned adjustment)
{
    return codec == AVCSelector ? FVM_UNSUPPORTED : create_codec(codec, width, height, deblocking, out, adjustment, 0, 0);
}


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
bool fvm_ffmpeg_avc_has()
{
    return avcodec_find_decoder(AV_CODEC_ID_H264) != 0;
}


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_ffmpeg_avc_create(const unsigned char *config, size_t size, FVM_FFmpegVideo **out)
{
    return create_codec(AVCSelector, 0, 0, 0, out, 0, config, size);
}


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
void fvm_ffmpeg_video_deblocking(FVM_FFmpegVideo *decoder, unsigned deblocking) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    decoder->codec->skip_loop_filter = deblocking == FVM_VIDEO_DEBLOCKING_DISABLED ? AVDISCARD_ALL : AVDISCARD_DEFAULT; /* Disable or restore the codec's default filter for later packets. */
} /* End the native operation. */


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_ffmpeg_video_push(FVM_FFmpegVideo *decoder, const unsigned char *packet, size_t size, bool &decoded) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    if (!decoder || !packet || !size || size > FVM_VIDEO_MAX_PACKET) /* Validate the handle and retained packet envelope. */
    { /* Begin the conditional operation. */
        return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
    } /* End the conditional operation. */
    if (av_new_packet(decoder->packet, (int)size) < 0) /* Allocate a copied packet with the native decoder's input padding. */
    { /* Begin the conditional operation. */
        return FVM_OUT_OF_MEMORY; /* Return an allocation failure to the owner. */
    } /* End the conditional operation. */
    std::memcpy(decoder->packet->data, packet, size); /* Copy retained SWF data into writable codec storage. */
    /* EN: SWF VideoFrame lacks FLV's frame-type byte; mark independently coded
     * ScreenVideo2 tiles so the SDK retains their priming dictionary.
     * RU: В SWF VideoFrame нет байта типа кадра FLV; отметить независимые блоки
     * ScreenVideo2, чтобы SDK сохранил словарь для следующих зависимых кадров.
     */
    if (decoder->codec->codec_id == AV_CODEC_ID_FLASHSV2 &&
        fvm_screen2_packet_is_key(packet, size))
    {
        decoder->packet->flags |= AV_PKT_FLAG_KEY;
    }
    const bool valid = decoder->codec->codec_id != AV_CODEC_ID_VP6A || alpha_offset(decoder->packet->data, size); /* Normalize the alpha offset only for VP6 with alpha. */
    const int sent = valid ? avcodec_send_packet(decoder->codec, decoder->packet) : AVERROR_INVALIDDATA; /* Submit valid bytes to the codec in timeline order. */
    av_packet_unref(decoder->packet); /* Release this packet after FFmpeg accepts or rejects it. */
    const int received = sent < 0 ? sent : avcodec_receive_frame(decoder->codec, decoder->frame); /* Receive one image or propagate the preceding send error. */
    if (received == AVERROR(EAGAIN) && sent >= 0) /* Leave the last frame in place when more compressed data is required. */
    { /* Begin the conditional operation. */
        return FVM_OK; /* Return success for this native operation. */
    } /* End the conditional operation. */
    if (received < 0) /* Handle malformed input or resource failure during decode. */
    { /* Begin the conditional operation. */
        return received == AVERROR(ENOMEM) ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT; /* Return a specific allocation or invalid-data status. */
    } /* End the conditional operation. */
    av_frame_unref(decoder->picture); /* Release the previous displayed picture. */
    av_frame_move_ref(decoder->picture, decoder->frame); /* Retain the newest decoded image without copying its internal planes. */
    decoded = true; /* Tell the timeline a fresh picture is ready. */
    return FVM_OK; /* Return success for this native operation. */
} /* End the native operation. */
/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_ffmpeg_avc_send(FVM_FFmpegVideo *decoder, const unsigned char *packet, size_t size,
                               unsigned long dts, double pts, bool key)
{
    if (!decoder || decoder->codec->codec_id != AV_CODEC_ID_H264 ||
        (packet == 0) != (size == 0) || size > FVM_VIDEO_MAX_PACKET || dts > FVM_AVC_DTS_MAX ||
        !(pts >= FVM_AVC_PTS_MIN && pts <= FVM_AVC_PTS_MAX))
    {
        return FVM_INVALID_ARGUMENT;
    }
    int sent;
    if (packet)
    {
        if (av_new_packet(decoder->packet, static_cast<int>(size)) < 0)
        {
            return FVM_OUT_OF_MEMORY;
        }
        std::memcpy(decoder->packet->data, packet, size);
        decoder->packet->dts = static_cast<int64_t>(dts);
        decoder->packet->pts = static_cast<int64_t>(pts);
        if (key)
        {
            decoder->packet->flags |= AV_PKT_FLAG_KEY;
        }
        sent = avcodec_send_packet(decoder->codec, decoder->packet);
        av_packet_unref(decoder->packet);
    }
    else
    {
        sent = avcodec_send_packet(decoder->codec, 0);
    }
    return sent < 0 ? (sent == AVERROR(ENOMEM) ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT) : FVM_OK;
}


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_ffmpeg_avc_receive(FVM_FFmpegVideo *decoder, FVM_AVCReceive &state, double &timestamp)
{
    if (!decoder || decoder->codec->codec_id != AV_CODEC_ID_H264)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const int received = avcodec_receive_frame(decoder->codec, decoder->frame);
    if (received == AVERROR(EAGAIN) || received == AVERROR_EOF)
    {
        state = received == AVERROR_EOF ? FVM_AVC_DRAINED : FVM_AVC_NEEDS_INPUT;
        return FVM_OK;
    }
    if (received < 0)
    {
        return received == AVERROR(ENOMEM) ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
    }
    const int64_t pts = decoder->frame->pts == AV_NOPTS_VALUE ? decoder->frame->best_effort_timestamp :
        decoder->frame->pts;
    if (pts == AV_NOPTS_VALUE || static_cast<double>(pts) < FVM_AVC_PTS_MIN || static_cast<double>(pts) > FVM_AVC_PTS_MAX)
    {
        av_frame_unref(decoder->frame);
        return FVM_INVALID_ARGUMENT;
    }
    av_frame_unref(decoder->picture);
    av_frame_move_ref(decoder->picture, decoder->frame);
    unsigned width, height;
    const FVM_Result result = fvm_ffmpeg_video_extent(decoder, width, height);
    if (result == FVM_OK)
    {
        timestamp = static_cast<double>(pts);
        state = FVM_AVC_PICTURE;
    }
    return result;
}
#else /* Supply the unavailable-codec branch without FFmpeg headers. */
bool fvm_ffmpeg_avc_has() { return false; }
FVM_Result fvm_ffmpeg_avc_create(const unsigned char *, size_t, FVM_FFmpegVideo **) { return FVM_UNSUPPORTED; }
FVM_Result fvm_ffmpeg_avc_send(FVM_FFmpegVideo *, const unsigned char *, size_t, unsigned long, double, bool)
{
    return FVM_UNSUPPORTED;
}
FVM_Result fvm_ffmpeg_avc_receive(FVM_FFmpegVideo *, FVM_AVCReceive &, double &) { return FVM_UNSUPPORTED; }
/* EN: Core builds report unavailable video explicitly. / RU: Базовая сборка сообщает об отсутствии видео. */
bool fvm_ffmpeg_video_has(unsigned) { return false; } /* The optional FFmpeg SDK is absent. */
void fvm_ffmpeg_video_destroy(FVM_FFmpegVideo *) { } /* No FFmpeg state exists in this build. */
void fvm_ffmpeg_video_deblocking(FVM_FFmpegVideo *, unsigned) { } /* No FFmpeg state exists in this build. */
FVM_Result fvm_ffmpeg_video_create(unsigned, unsigned, unsigned, unsigned, FVM_FFmpegVideo **, unsigned) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    return FVM_UNSUPPORTED; /* Report that this backend cannot perform the operation. */
} /* End the native operation. */
FVM_Result fvm_ffmpeg_video_push(FVM_FFmpegVideo *, const unsigned char *, size_t, bool &) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    return FVM_UNSUPPORTED; /* Report that this backend cannot perform the operation. */
} /* End the native operation. */
FVM_Result fvm_ffmpeg_video_pixels(FVM_FFmpegVideo *, fvm_detail::vector<unsigned char> &) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    return FVM_UNSUPPORTED; /* Report that this backend cannot perform the operation. */
} /* End the native operation. */


/* EN/RU: See swf_backends.hpp. / См. swf_backends.hpp. */
FVM_Result fvm_ffmpeg_video_extent(FVM_FFmpegVideo *, unsigned &, unsigned &)
{
    return FVM_UNSUPPORTED;
}
#endif /* Close the conditional implementation or include guard. */

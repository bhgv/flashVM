/* Copyright (c) 2026 bhgv
 * EN: Route embedded SWF video packets to the owning codec backend.
 * RU: Направлять встроенные видеопакеты SWF в соответствующий декодер.
 */
#include "swf_backends.hpp" /* Use the common private codec interface. */
#include <new> /* Use nonthrowing allocation for native handles. */


/* EN: Own one decoder and its history, both bound to the calling thread.
 * RU: Владеть одним декодером и его историей в потоке вызова.
 */
struct FVM_VideoDecoder /* Define the per-instance decoder handle. */
{ /* Begin the layout of the owned decoder state. */
    FVM_ScreenVideo *screen; /* Non-null for ZLIB ScreenVideo. */
    FVM_FFmpegVideo *ffmpeg; /* Non-null for one codec supplied by FFmpeg. */
    unsigned width;         /* Declared width or zero for a coded extent. */
    unsigned height;        /* Declared height or zero for a coded extent. */

    /* EN: Prepare an empty handle that can be destroyed on any error.
     * RU: Подготовить пустой дескриптор, освобождаемый при любой ошибке. */
    FVM_VideoDecoder(unsigned w, unsigned h) : screen(0), ffmpeg(0), width(w), height(h) /* Start with neither backend registered. */
    { /* Begin the native operation. */
    } /* End the native operation. */

    /* EN: Release the active codec without consulting the VM.
     * RU: Освободить активный кодек без обращения к VM. */
    ~FVM_VideoDecoder() /* Release the active backend through its private API. */
    { /* Begin the native operation. */
        fvm_screen_video_destroy(screen); /* Dispose the portable backend if active. */
        fvm_ffmpeg_video_destroy(ffmpeg); /* Dispose the optional codec if active. */
    } /* End the native operation. */
}; /* End the layout of the owned decoder state. */


/* EN/RU: See video.hpp. / См. video.hpp. */
bool fvm_video_decoder_has(unsigned codec) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    return codec == FVM_VIDEO_SCREEN || fvm_ffmpeg_video_has(codec); /* Recognize ScreenVideo in every build and query other codecs separately. */
} /* End the native operation. */


/* EN/RU: See video.hpp. / См. video.hpp. */
FVM_Result fvm_video_decoder_create(unsigned codec, unsigned width, unsigned height, unsigned deblocking, /* Implement the backend contract documented above. */
    FVM_VideoDecoder **out, unsigned adjustment) /* Provide the destination for the transferred decoder owner. */
{ /* Begin the native operation. */
    if (!out || (width == 0) != (height == 0) || (!width && codec == FVM_VIDEO_SCREEN) ||
        width > FVM_VIDEO_MAX_EXTENT || height > FVM_VIDEO_MAX_EXTENT) /* Validate the caller's output and image bounds before allocating. */
    { /* Begin the conditional operation. */
        return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
    } /* End the conditional operation. */
    FVM_VideoDecoder *decoder = new (std::nothrow) FVM_VideoDecoder(width, height); /* Allocate the common decoder owner. */
    if (!decoder) /* Stop when the decoder owner could not be allocated. */
    { /* Begin the conditional operation. */
        return FVM_OUT_OF_MEMORY; /* Return an allocation failure to the owner. */
    } /* End the conditional operation. */
    const FVM_Result result = codec == FVM_VIDEO_SCREEN ? fvm_screen_video_create(width, height, &decoder->screen) : /* Select the lossless builtin or request an FFmpeg implementation. */
        fvm_ffmpeg_video_create(codec, width, height, deblocking, &decoder->ffmpeg, adjustment); /* Pass validated dimensions and options to the optional bridge. */
    if (result == FVM_OK) /* Publish the owner after successful backend setup. */
    { /* Begin the conditional operation. */
        *out = decoder; /* Transfer ownership of the opened decoder. */
    } /* End the conditional operation. */
    else /* Dispose resources when backend setup fails. */
    { /* Begin the fallback branch. */
        delete decoder; /* Release the owned decoder state. */
    } /* End the fallback branch. */
    return result; /* Forward the native status to the caller. */
} /* End the native operation. */


/* EN/RU: See video.hpp. / См. video.hpp. */
void fvm_video_decoder_destroy(FVM_VideoDecoder *decoder) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    delete decoder; /* Release the owned decoder state. */
} /* End the native operation. */


/* EN/RU: See video.hpp. / См. video.hpp. */
FVM_Result fvm_video_decoder_push(FVM_VideoDecoder *decoder, const unsigned char *packet, size_t size, bool &decoded) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    if (!decoder || !packet || !size || size > FVM_VIDEO_MAX_PACKET) /* Validate the handle and retained packet envelope. */
    { /* Begin the conditional operation. */
        return FVM_INVALID_ARGUMENT; /* Reject the invalid parameter or packet. */
    } /* End the conditional operation. */
    return decoder->screen ? fvm_screen_video_push(decoder->screen, packet, size, decoded) : /* Decode on the selected backend. */
        fvm_ffmpeg_video_push(decoder->ffmpeg, packet, size, decoded); /* Forward the encoded packet to the FFmpeg instance. */
} /* End the native operation. */


/* EN/RU: See video.hpp. / См. video.hpp. */
void fvm_video_decoder_deblocking(FVM_VideoDecoder *decoder, unsigned deblocking) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    if (decoder && decoder->ffmpeg) /* Only the FFmpeg backend uses codec loop filtering. */
    { /* Begin the conditional operation. */
        fvm_ffmpeg_video_deblocking(decoder->ffmpeg, deblocking); /* Update the preference on the owner's existing decoder. */
    } /* End the conditional operation. */
} /* End the native operation. */


/* EN/RU: See video.hpp. / См. video.hpp. */
FVM_Result fvm_video_decoder_pixels(FVM_VideoDecoder *decoder, fvm_detail::vector<unsigned char> &out) /* Implement the backend contract documented above. */
{ /* Begin the native operation. */
    return decoder->screen ? fvm_screen_video_pixels(decoder->screen, out) : /* Copy the portable ScreenVideo picture or fall through to FFmpeg. */
        fvm_ffmpeg_video_pixels(decoder->ffmpeg, out); /* Copy the latest picture through the optional bridge. */
} /* End the native operation. */


/* EN/RU: See video.hpp. / См. video.hpp. */
FVM_Result fvm_video_decoder_extent(FVM_VideoDecoder *decoder, unsigned &width, unsigned &height)
{
    if (!decoder)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (decoder->ffmpeg)
    {
        return fvm_ffmpeg_video_extent(decoder->ffmpeg, width, height);
    }
    width = decoder->width;
    height = decoder->height;
    return FVM_OK;
}


/* EN/RU: See avc_decoder.hpp. / См. avc_decoder.hpp. */
bool fvm_avc_decoder_has()
{
    return fvm_ffmpeg_avc_has();
}


/* EN/RU: See avc_decoder.hpp. / См. avc_decoder.hpp. */
FVM_Result fvm_avc_decoder_create(const unsigned char *config, size_t size, FVM_VideoDecoder **out)
{
    if (!out || !config || !size || size > FVM_VIDEO_MAX_PACKET)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_VideoDecoder *decoder = new (std::nothrow) FVM_VideoDecoder(0, 0);
    if (!decoder)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = fvm_ffmpeg_avc_create(config, size, &decoder->ffmpeg);
    if (result != FVM_OK)
    {
        delete decoder;
        return result;
    }
    *out = decoder;
    return FVM_OK;
}


/* EN/RU: See avc_decoder.hpp. / См. avc_decoder.hpp. */
FVM_Result fvm_avc_decoder_send(FVM_VideoDecoder *decoder, const unsigned char *packet,
                                size_t size, unsigned long dts, double pts, bool key)
{
    return decoder && decoder->ffmpeg ? fvm_ffmpeg_avc_send(decoder->ffmpeg, packet, size, dts, pts, key) :
        FVM_INVALID_ARGUMENT;
}


/* EN/RU: See avc_decoder.hpp. / См. avc_decoder.hpp. */
FVM_Result fvm_avc_decoder_receive(FVM_VideoDecoder *decoder, FVM_AVCReceive &state, double &timestamp)
{
    return decoder && decoder->ffmpeg ? fvm_ffmpeg_avc_receive(decoder->ffmpeg, state, timestamp) :
        FVM_INVALID_ARGUMENT;
}

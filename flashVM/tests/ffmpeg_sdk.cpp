/* Copyright (c) 2026 bhgv
 * EN: Verify that the source-built multimedia SDK exposes the required decoders.
 * RU: Проверить наличие нужных декодеров в SDK мультимедиа, собранном из исходников.
 */
#ifndef __STDC_CONSTANT_MACROS
#define __STDC_CONSTANT_MACROS
#endif
#include <stdio.h>
#include <string.h>
#ifdef MEDIA
extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavdevice/avdevice.h>
#include <libavformat/avformat.h>
}
#endif


/* EN: Verify linked SDK identity and available decoders; return 0 on success.
 * No external FFmpeg executable, input file or device is needed.
 * RU: Проверить версию связанного SDK и доступность декодеров; 0 при успехе.
 * Внешний FFmpeg, входные файлы и устройства не требуются.
 */
int main()
{
#ifdef MEDIA
    const char *names[] = {
        "pcm_s16le", "pcm_u8", "adpcm_swf", "mp3float", "aac", "nellymoser",
        "flv", "vp6f", "vp6a", "flashsv", "flashsv2", "h264", "png"
    };
    const char *version = av_version_info();
    printf("Linked FFmpeg: %s\n", version);
#ifdef FVM_FFMPEG_BUNDLED
    if (!strstr(version, "6.1.6") && strncmp(version, "f1e3a2bf7a", 10) != 0)
    {
        fprintf(stderr, "Expected FFmpeg 6.1.6 or pinned Git revision, got %s\n", version);
        return 1;
    }
#endif
    for (unsigned index = 0; index < sizeof(names) / sizeof(names[0]); ++index)
    {
        if (!avcodec_find_decoder_by_name(names[index]))
        {
            fprintf(stderr, "Required decoder missing: %s\n", names[index]);
            return 1;
        }
    }
#if defined(FVM_FFMPEG_BUNDLED) && defined(__linux__) && !defined(__ANDROID__)
    avdevice_register_all();
    if (!av_find_input_format("video4linux2"))
    {
        fprintf(stderr, "Linux V4L2 input format is missing\n");
        return 1;
    }
#endif
    printf("All %u required decoders registered\n",
           (unsigned)(sizeof(names) / sizeof(names[0])));
#else
    puts("NO_MEDIA: no FFmpeg SDK linked");
#endif
    return 0;
}

/* Copyright (c) 2026 bhgv
 * EN: Inspect SWF video records and retain bounded, relocatable packet ranges.
 * RU: Разбор видеозаписей SWF и хранение ограниченных диапазонов пакетов.
 */
#ifndef FVM_SWF_VIDEO_HPP
#define FVM_SWF_VIDEO_HPP /* Guard the native video dictionary and codec boundary. */
#include "flashvm/flashvm.h"
#include "../details/hash_table.hpp"
#include "../details/vector.hpp"

#define FVM_SWF_DEFINE_VIDEO 60U          /* DefineVideoStream tag identifier. */
#define FVM_SWF_VIDEO_FRAME 61U           /* VideoFrame tag identifier. */
#define FVM_VIDEO_EMPTY 0U                /* Empty authored display surface with no encoded packets. */
#define FVM_VIDEO_SORENSON 2U             /* Sorenson Spark coded image. */
#define FVM_VIDEO_SCREEN 3U               /* ScreenVideo coded image. */
#define FVM_VIDEO_VP6 4U                  /* On2 VP6 coded image, without FLV adjustment byte. */
#define FVM_VIDEO_VP6_ALPHA 5U            /* On2 VP6 coded color and alpha streams. */
#define FVM_VIDEO_SCREEN2 6U              /* ScreenVideo version 2 coded image. */
#define FVM_VIDEO_MAX_EXTENT 2880U        /* Maximum dimension of the backing VM bitmap. */
#define FVM_VIDEO_DEFAULT_WIDTH 320U      /* Default width of a scripted Video in pixels. */
#define FVM_VIDEO_DEFAULT_HEIGHT 240U     /* Default height of a scripted Video in pixels. */
#define FVM_VIDEO_MAX_PACKET (8U * 1024U * 1024U) /* Bound one retained compressed record. */
#define FVM_VIDEO_DEBLOCKING_MAX 7U       /* Highest assigned AVM1 deblocking selector. */
#define FVM_VIDEO_DEBLOCKING_DISABLED 1U  /* Suppress codec deblocking. */


/* EN: Reference one validated packet inside the canonical SWF byte buffer.
 * RU: Диапазон проверенного видеопакета в каноническом буфере SWF. */
struct FVM_SWFVideoPacket
{
    size_t offset; /* Start of the compressed data. */
    size_t size;   /* Bytes inside the corresponding VideoFrame record. */
};


/* EN: Keep the definition and its frames in the owning movie dictionary.
 * RU: Хранить описание видео и кадры в словаре фильма. */
struct FVM_SWFVideo
{
    unsigned width;       /* Declared display width. */
    unsigned height;      /* Declared display height. */
    unsigned count;       /* Number of frame indices in this stream. */
    unsigned codec;       /* SWF codec selector. */
    unsigned deblocking;  /* Source deblocking option. */
    bool smoothing;       /* Source image interpolation option. */
    fvm_detail::map<unsigned long, FVM_SWFVideoPacket> packets; /* Indexed by the authored frame number. */


    /* EN: Prepare an empty definition. / RU: Подготовить пустое описание. */
    FVM_SWFVideo() : width(0), height(0), count(0), codec(0), deblocking(0), smoothing(false)
    {
    }
};

typedef fvm_detail::map<unsigned long, FVM_SWFVideo> FVM_SWFVideos;
struct FVM_VideoDecoder; /* Owned native decoder. Valid on the movie owner thread. */


/* EN: Validate a video stream definition or a packet against prior definitions.
 * RU: Проверить описание видеопотока или пакет по ранее заданным описаниям. */
FVM_Result fvm_swf_video_tag(FVM_SWFVideos &videos, fvm_detail::map<unsigned long, bool> &known,
    const unsigned char *source, size_t at, size_t count, unsigned tag, unsigned version, bool root);


/* [GC:] EN: Translate parsed definitions and their packet ranges into owned graph values.
 * RU: Скопировать описания и пакеты в управляемые значения словаря. */
FVM_Result fvm_swf_video_build(FVM_Context *context, FVM_Object *definitions,
    const fvm_detail::vector<unsigned char> &source, const FVM_SWFVideos &videos);


/* EN: Check whether this build has a decoder for a known SWF codec.
 * RU: Проверить наличие декодера для известного кодека SWF. */
bool fvm_video_decoder_has(unsigned codec);


/* EN: Open one decoder for a validated visible extent. Two zero dimensions
 * select the decoded extent for optional codecs. VP6 FLV crop is supplied in
 * the packed adjustment byte. out owns the decoder on success.
 * RU: Открыть декодер проверенного размера. Два нулевых размера выбирают
 * размер декодера для дополнительных кодеков. Для VP6 FLV передаётся
 * упакованный байт обрезки. При успехе out владеет декодером. */
FVM_Result fvm_video_decoder_create(unsigned codec, unsigned width, unsigned height, unsigned deblocking,
    FVM_VideoDecoder **out, unsigned adjustment = 0);


/* EN: Feed an ordered packet and set decoded if it produced a new picture.
 * RU: Декодировать следующий пакет и установить decoded при появлении кадра. */
FVM_Result fvm_video_decoder_push(FVM_VideoDecoder *decoder, const unsigned char *packet, size_t size, bool &decoded);


/* EN: Apply a deblocking preference for the decoder's subsequent packets.
 * RU: Установить режим устранения блочности для последующих пакетов. */
void fvm_video_decoder_deblocking(FVM_VideoDecoder *decoder, unsigned deblocking);


/* EN: Copy the latest decoded picture into a visible straight RGBA raster.
 * RU: Скопировать последний декодированный кадр в видимый растр RGBA. */
FVM_Result fvm_video_decoder_pixels(FVM_VideoDecoder *decoder, fvm_detail::vector<unsigned char> &out);


/* EN: Read the current validated picture extent, or report invalid input
 * if a dynamic decoder has no picture. RU: Получить проверенный размер
 * текущего кадра или ошибку, если кадра ещё нет. */
FVM_Result fvm_video_decoder_extent(FVM_VideoDecoder *decoder, unsigned &width, unsigned &height);


/* EN: Close a decoder, permitting an empty owner. / RU: Освободить декодер или пустую ссылку. */
void fvm_video_decoder_destroy(FVM_VideoDecoder *decoder);
#endif

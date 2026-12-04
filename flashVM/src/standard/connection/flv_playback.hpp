/* Copyright (c) 2026 bhgv
 * EN: Bounded FLV indexing and seekable owner-thread ScreenVideo decoding.
 * RU: Ограниченный разбор FLV и декодирование ScreenVideo с перемоткой у владельца.
 */
#ifndef FVM_FLV_PLAYBACK_HPP
#define FVM_FLV_PLAYBACK_HPP /* Private retained FLV decoder and timestamp index. */
#include "../../swf/video.hpp"

#define FVM_FLV_MAX_SOURCE (16UL * 1024UL * 1024UL) /* Maximum buffered FLV size per stream. */
#define FVM_FLV_MAX_FRAMES 65535U                   /* Maximum video records in a retained file. */
#define FVM_FLV_FRAMES_PER_POLL 8U                  /* Bound decoding and seek work per owner turn. */
#define FVM_FLV_TIME_SCALE 1000.0                   /* Milliseconds per ActionScript time unit. */

/* EN: Index one payload, including the preceding independent keyframe.
 * RU: Индекс пакета с позицией предыдущего независимого кадра. */
struct FVM_FLVFrame
{
    size_t offset;          /* First compressed byte in the retained body. */
    size_t size;            /* Counted compressed data length. */
    size_t key;             /* Index of nearest preceding keyframe. */
    unsigned long time;    /* Timestamp relative to the first video packet, in milliseconds. */
};

/* EN: Own one validated FLV and a rewindable decoder on the VM thread.
 * RU: Владеть одним проверенным FLV и декодером в потоке VM. */
struct FVM_FLVPlayback
{
    fvm_detail::vector<unsigned char> bytes; /* Retained bytes copied from the owner's GET sink. */
    fvm_detail::vector<FVM_FLVFrame> frames;  /* Video timestamps and payload ranges in order. */
    fvm_detail::vector<unsigned char> pixels; /* Latest visible RGBA picture. */
    FVM_VideoDecoder *decoder;                /* Decoder history since the preceding keyframe. */
    size_t next;                              /* Index of the next packet to feed. */
    size_t parsed;                            /* First unparsed byte after the FLV header and complete tags. */
    unsigned long origin;                     /* Timestamp of the first indexed video tag. */
    unsigned width;                          /* Pixel dimensions of all pictures in this file. */
    unsigned height;                         /* Pixel dimensions of all pictures in this file. */

    FVM_FLVPlayback();
    ~FVM_FLVPlayback();

    /* EN: Free the decoder, source and index. / RU: Освободить декодер, источник и индекс. */
    void reset();

    /* EN: Rewind decoder history to the keyframe for time_ms. Borrow nothing.
     * RU: Перемотать историю декодера к ключевому кадру для time_ms. */
    void seek(double time_ms);

    /* EN: Copy and parse consecutive borrowed bytes on context's owner thread.
     * Final input must end on a tag boundary and contain video.
     * RU: Скопировать и разобрать очередные байты в потоке-владельце context.
     * Последняя порция должна заканчиваться на границе записи и содержать видео. */
    FVM_Result append(FVM_Context *context, const void *input, size_t count, bool final);

    /* EN: Consume up to the per-poll packet budget until time_ms. Set changed on a new picture.
     * RU: Обработать ограниченное число пакетов до time_ms. Установить changed при новом кадре. */
    FVM_Result advance(FVM_Context *context, double time_ms, bool &changed);

  private:

    FVM_FLVPlayback(const FVM_FLVPlayback &);            /* Decoder history has one owner. */
    FVM_FLVPlayback &operator=(const FVM_FLVPlayback &); /* Decoder history has one owner. */
};
#endif

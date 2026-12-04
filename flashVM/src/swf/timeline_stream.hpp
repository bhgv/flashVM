/* Copyright (c) 2026 bhgv
 * EN: Validate stream tags and keep decoded block boundaries in the MovieClip graph.
 * RU: Проверка тегов потока и сохранение границ декодированных блоков в графе MovieClip.
 */
#ifndef FVM_SWF_TIMELINE_STREAM_HPP
#define FVM_SWF_TIMELINE_STREAM_HPP /* Private importer data for a child timeline. */
#include "flashvm/swf_stream_sound.h"
#include "../details/vector.hpp"

namespace fvm_swf
{


/* EN: Borrow one authored block in its own timeline and header segment.
 * RU: Заимствовать авторский блок с его шкалой и сегментом заголовка. */
struct TimelineStreamBlock
{
    size_t offset;      /* Byte offset in the canonical SWF. */
    size_t size;        /* Exact wire payload size. */
    unsigned int frame; /* One-based frame in the owning timeline. */
    unsigned int segment; /* Distinguishes consecutive headers with identical formats. */
    unsigned int format;  /* Source SoundFormat from the stream header. */
    unsigned int rate;    /* Source sample frames per second. */
    unsigned int bits;    /* Source bits per channel. */
    unsigned int channels; /* One or two channels. */
    int latency;          /* Initial MP3 trim in source frames. */
};


/* EN: Collect validated child stream controls in authoring order.
 * RU: Собирать проверенные команды дочернего потока в исходном порядке. */
struct TimelineStream
{
    FVM_SWFStreamSoundInfo header; /* Most recent validated source geometry. */
    unsigned int segment;         /* Zero before the first header. */
    fvm_detail::vector<TimelineStreamBlock> blocks; /* Retained ranges only, no duplicate payloads. */


    /* EN: Start before the first header. / RU: Начать до первого заголовка. */
    TimelineStream() : header(), segment(0)
    {
    }
};


/* EN: Validate and index one header or block from its bounded wire range.
 * RU: Проверить и индексировать заголовок либо блок из ограниченного диапазона SWF. */
FVM_Result read_timeline_stream(const unsigned char *source, size_t offset, size_t size,
    unsigned int tag, unsigned int version, unsigned int frame, TimelineStream &);


/* [GC:] EN: Prepare each segment's PCM and index portable samples by their one-based frame.
 * RU: Подготовить PCM каждого сегмента и индексировать переносимые сэмплы по номерам кадров с единицы. */
FVM_Result build_timeline_stream(FVM_Context *, FVM_Object *frames, const fvm_detail::vector<unsigned char> &,
    const TimelineStream &, size_t *remaining);
}
#endif

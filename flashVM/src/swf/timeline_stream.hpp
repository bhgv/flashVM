/* Copyright (c) 2026 bhgv
 * EN: Validate PCM stream tags and keep their frame boundaries in the MovieClip graph.
 * RU: Проверка тегов потока PCM и сохранение границ кадров в графе MovieClip.
 */
#ifndef FVM_SWF_TIMELINE_STREAM_HPP
#define FVM_SWF_TIMELINE_STREAM_HPP /* Private importer data for a child timeline. */
#include "flashvm/swf_stream_sound.h"
#include "../details/vector.hpp"

namespace fvm_swf
{


/* EN: Borrow one authored block in its own timeline and header segment.
 * RU: Заимствовать авторский блок с его шкалой и сегментом заголовка. */
struct TimelinePCMBlock
{
    size_t offset;      /* Byte offset in the canonical SWF. */
    size_t size;        /* Exact complete PCM payload size. */
    unsigned int frame; /* One-based frame in the owning timeline. */
    unsigned int segment; /* Distinguishes consecutive headers with identical formats. */
    unsigned int format;  /* Native or little-endian Flash PCM. */
    unsigned int rate;    /* Source sample frames per second. */
    unsigned int bits;    /* Source bits per channel. */
    unsigned int channels; /* One or two channels. */
};


/* EN: Collect validated child stream controls in authoring order.
 * RU: Собирать проверенные команды дочернего потока в исходном порядке. */
struct TimelinePCM
{
    FVM_SWFStreamSoundInfo header; /* Most recent validated source geometry. */
    unsigned int segment;         /* Zero before the first header. */
    fvm_detail::vector<TimelinePCMBlock> blocks; /* Retained ranges only, no duplicate payloads. */


    /* EN: Start before the first header. / RU: Начать до первого заголовка. */
    TimelinePCM() : header(), segment(0)
    {
    }
};


/* EN: Validate and index one header or block; only complete PCM frames are accepted.
 * RU: Проверить и индексировать заголовок или блок. Допускаются полные кадры PCM. */
FVM_Result read_timeline_stream(const unsigned char *source, size_t offset, size_t size,
    unsigned int tag, unsigned int version, unsigned int frame, TimelinePCM &);


/* [GC:] EN: Copy validated blocks as counted data and index by their one-based frame.
 * RU: Скопировать проверенные блоки и индексировать по номерам кадров с единицы. */
FVM_Result build_timeline_stream(FVM_Context *, FVM_Object *frames, const fvm_detail::vector<unsigned char> &,
    const TimelinePCM &);
}
#endif

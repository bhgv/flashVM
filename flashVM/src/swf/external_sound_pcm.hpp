/* Copyright (c) 2026 bhgv
 * EN: Decode bounded file MP3 into one native interleaved buffer.
 * RU: Декодирование ограниченного файла MP3 в чередующийся нативный буфер.
 */
#ifndef FVM_EXTERNAL_SOUND_PCM_HPP
#define FVM_EXTERNAL_SOUND_PCM_HPP /* Guard private file decoder interface. */
#include "../details/vector.hpp"
#include "flashvm/flashvm.h"
#include "sound_mp3.hpp"


/* EN: Own decoded samples at their original rate and channel count.
 * RU: Владеть декодированными сэмплами с исходной частотой и числом каналов. */
struct FVM_ExternalSoundPCM
{
    fvm_detail::vector<short> samples; /* Interleaved S16, exactly one element per channel per frame. */
    unsigned int rate;                /* Samples per second, set only after successful decode. */
    unsigned int channels;            /* One or two channels, set only after successful decode. */
};


/* EN: Inspect and decode borrowed file bytes under the PCM byte limit. On
 * success swap decoded PCM into out; on error leave out unchanged. Safe on
 * the context owner only because packet work is charged to that context.
 * RU: Проверить и декодировать заимствованные байты в пределах лимита PCM.
 * При успехе заменить out, при ошибке сохранить его. Вызывать в потоке
 * владельца контекста, которому начисляется работа над пакетами. */
FVM_Result fvm_external_sound_decode(FVM_Context *context, const void *input, size_t size, size_t limit,
    FVM_ExternalSoundPCM &out);


/* EN: Decode successive complete file packets with one MPEG reservoir.
 * RU: Декодировать последовательные пакеты файла с одним буфером истории MPEG. */
class FVM_ExternalSoundStream
{
    FVM_SWFMP3Decoder decoder_;                   /* Native MPEG reservoir and last decoded frame. */
    fvm_detail::vector<unsigned char> encoded_;   /* Counted request bytes to check the full terminal response. */
    size_t encoded_capacity_;                     /* Actual requested capacity of encoded_. */
    size_t sample_capacity_;                      /* Actual requested number of channel values in the PCM vector. */
    size_t offset_;                               /* Next MPEG packet or the optional ID3v1 footer. */
    bool header_;                                 /* Initial ID3v2 record has been checked and skipped. */

  public:


    /* EN: Prepare an empty decoder before the first chunk. / RU: Подготовить пустой декодер. */
    FVM_ExternalSoundStream();


    /* EN: Consume the next borrowed chunk, or the full body on final delivery. Append complete
     * frames to the Sound-owned pcm. Count input and PCM allocations against limit. Parsing
     * errors are terminal for this decoder and may follow previously accepted frames.
     * RU: Принять заимствованную порцию или полное тело при завершении. Добавить готовые кадры
     * в PCM объекта Sound. Учесть вход и PCM в пределах limit. Ошибка завершает работу
     * декодера и может появиться после ранее принятых кадров. */
    FVM_Result append(FVM_Context *context, const void *input, size_t size, bool final, size_t limit,
        FVM_ExternalSoundPCM &pcm);


    /* EN: Report reserved buffer bytes without double-counting initialized values.
     * RU: Вернуть объём зарезервированных буферов без повторного подсчёта значений. */
    size_t retained() const;


    /* EN: Report the capacity of the decoded PCM vector in bytes.
     * RU: Вернуть ёмкость декодированного вектора PCM в байтах. */
    size_t pcm_bytes() const;
};
#endif

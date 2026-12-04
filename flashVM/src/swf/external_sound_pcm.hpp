/* Copyright (c) 2026 bhgv
 * EN: Decode bounded file MP3 into one native interleaved buffer.
 * RU: Декодирование ограниченного файла MP3 в чередующийся нативный буфер.
 */
#ifndef FVM_EXTERNAL_SOUND_PCM_HPP
#define FVM_EXTERNAL_SOUND_PCM_HPP /* Guard private file decoder interface. */
#include "../details/vector.hpp"
#include "flashvm/flashvm.h"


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
#endif

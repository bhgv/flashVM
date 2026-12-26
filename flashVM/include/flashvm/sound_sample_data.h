/* Copyright (c) 2026 bhgv
 * EN: Decode the SWF 10 dynamic-audio block without VM or device dependencies.
 * RU: Декодировать блок динамического звука SWF 10 без VM и устройства.
 */
#ifndef FLASHVM_SOUND_SAMPLE_DATA_H
#define FLASHVM_SOUND_SAMPLE_DATA_H
#include "sound_pcm_extract.h"

#define FVM_SOUND_SAMPLE_DATA_MIN_FRAMES 2048U /* EN/RU: Refill threshold / Порог продолжения. */
#define FVM_SOUND_SAMPLE_DATA_MAX_FRAMES 8192U /* EN/RU: Maximum callback block / Максимальный блок. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Decode a complete buffer of interleaved stereo IEEE binary32 samples at
 * 44.1 kHz. bytes is a whole number of eight-byte frames (0..8192); little
 * selects big-endian (0) or little-endian (1). Destination owns capacity
 * signed-short samples (not frames). Finite values are rounded to the nearest
 * S16, ties away from zero, saturated to [-32768,32767]. Infinity saturates;
 * NaN becomes silence. *frames receives the number of decoded stereo frames;
 * *stream_open is 1 iff another callback is needed (>=2048 frames). Both
 * outputs are required and cleared on error; destination is unchanged.
 * Null destination/capacity=0 queries geometry without reading sample values.
 * Inputs and outputs are disjoint. No allocation, VM, callbacks, or I/O;
 * caller owns buffers and serializes access.
 * RU: Декодировать целый буфер чередующихся stereo IEEE binary32 44,1 кГц.
 * bytes кратно восьми (0..8192 кадров); little: big-endian (0) или
 * little-endian (1). Destination содержит capacity значений S16 (не кадров).
 * Конечные значения округляются к ближайшему S16 с половинами от нуля,
 * насыщаются до [-32768,32767]. Бесконечность насыщается; NaN даёт тишину.
 * *frames — декодированные стереокадры; *stream_open=1 при необходимости
 * нового вызова (>=2048 кадров). Оба результата обязательны и обнуляются
 * при ошибке; destination не меняется. Нулевой destination/capacity=0
 * запрашивает геометрию, не читая значения. Буферы не пересекаются.
 * Без выделений, VM, callback и I/O; владение и сериализация у вызывающего.
 */
FVM_API FVM_Result fvm_sound_sample_data_pcm(const unsigned char *data, size_t bytes,
    int little, short *destination, size_t capacity, size_t *frames, int *stream_open);

#ifdef __cplusplus
}
#endif
#endif

/* Copyright (c) 2026 bhgv
 * EN: Stateless conversion of admitted S16 source PCM to stereo float32 at 44.1 kHz.
 * RU: Преобразование разрешённого PCM S16 в stereo float32 44,1 кГц без состояния.
 */
#ifndef FLASHVM_SOUND_PCM_EXTRACT_H
#define FLASHVM_SOUND_PCM_EXTRACT_H
#include "flashvm.h"
#include <stddef.h>

#define FVM_SOUND_EXTRACT_RATE 44100U     /* EN/RU: Output Hz / Частота выхода. */
#define FVM_SOUND_EXTRACT_CHANNELS 2U     /* EN/RU: Stereo pair / Стереопара. */
#define FVM_SOUND_EXTRACT_FLOAT_BYTES 4U  /* EN/RU: IEEE binary32 bytes / Байты IEEE binary32. */
#define FVM_SOUND_EXTRACT_FRAME_BYTES 8U  /* EN/RU: Bytes per pair / Байты на пару. */
#define FVM_SOUND_EXTRACT_MAX_RATE 192000U /* EN/RU: Source Hz limit / Лимит частоты источника. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Convert up to length output frames, starting at first (44.1 kHz units).
 * pcm points to frames*channels aligned signed 16-bit samples at rate Hz
 * (1..MAX_RATE), channels=1 or 2. Mono is duplicated. destination is caller
 * storage of capacity bytes; little=0 big-endian, 1 little-endian. Null
 * destination with capacity=0 queries actual writable frames in *written.
 * Final fractional source position holds its last sample. EOF returns zero.
 * Errors clear *written (required) and leave destination untouched.
 * Input, destination and written must be disjoint; no ownership, allocation,
 * VM, host I/O or callbacks. Caller serializes access and bounds length/work.
 * RU: Преобразовать до length выходных кадров начиная с first (44,1 кГц).
 * pcm: frames*channels выровненных значений S16 с частотой rate Гц
 * (1..MAX_RATE), channels=1 или 2; моно дублируется. destination: буфер
 * capacity байт; little=0 big-endian, 1 little-endian. Нулевой destination
 * и capacity=0 запрашивают фактическое число кадров в *written.
 * Последняя дробная позиция удерживает последний отсчёт. EOF возвращает ноль.
 * При ошибке *written (обязателен) обнуляется, destination не меняется.
 * Вход, выход и written не пересекаются; без владения, выделений,
 * VM, ввода-вывода и callback. Вызвавший сериализует доступ и ограничивает работу.
 */
FVM_API FVM_Result fvm_sound_pcm_extract(const short *pcm, size_t frames, unsigned int rate,
    unsigned int channels, size_t first, size_t length, int little, unsigned char *destination,
    size_t capacity, size_t *written);

#ifdef __cplusplus
}
#endif
#endif

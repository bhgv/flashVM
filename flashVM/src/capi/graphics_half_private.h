/* Copyright (c) 2026 bhgv
 * EN: Portable finite binary16 decoder, independent of host float byte order.
 * RU: Переносимый декодер конечного binary16 независимо от порядка байтов хоста.
 */
#ifndef FLASHVM_GRAPHICS_HALF_PRIVATE_H
#define FLASHVM_GRAPHICS_HALF_PRIVATE_H
#include "flashvm/graphics_texture_half.h"

#define FVM_HALF_MAX_FINITE 65504.0 /* Finite magnitude limit / Предел конечного модуля. */
#define FVM_HALF_COMPONENT_BYTES 2U /* One binary16 / Один binary16. */
#define FVM_HALF_EXP_MASK 0x7c00U /* Five exponent bits / Пять бит экспоненты. */
#define FVM_HALF_SIGN_MASK 0x8000U /* Sign bit / Знак. */
#define FVM_HALF_FRACTION_MASK 0x03ffU /* Ten fraction bits / Десять бит дроби. */
#define FVM_HALF_EXP_SHIFT 10U /* Exponent bit offset / Смещение экспоненты. */
#define FVM_HALF_EXP_BIAS 15 /* Binary16 bias / Смещение порядка. */
#define FVM_HALF_FRACTION_SCALE 1024U /* Implicit normal leading bit / Скрытый старший бит. */

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Compact a private scratch buffer of complete little-endian RGBA32F
 * texels to RGBA16F in place. Discard scratch on error, possibly partial.
 * RU: Сжать целые тексели RGBA32F little-endian в RGBA16F на месте.
 * При ошибке отбросить весь рабочий буфер, возможна частичная запись. */
FVM_Result fvm_graphics_half_pack_floats(unsigned char *scratch,size_t bytes);

/* EN: Verify all counted little-endian binary16 words are finite; even
 * byte count is required, borrowed storage is read only. No allocation.
 * RU: Проверить конечность всех little-endian binary16; требуется чётное
 * число байтов, память только читается. Без выделения. */
int fvm_graphics_half_finite(const unsigned char *data,size_t bytes);


/* EN: Decode four finite words to doubles; exact subnormal/normal values,
 * no clamp. On a nonfinite word the entire output remains unchanged.
 * RU: Декодировать четыре конечных слова в double, точно включая
 * субнормальные; без clamp. При неконечном весь выход неизменен. */
FVM_Result fvm_graphics_half_texel(const unsigned char *data,double *out);


/* EN: Replace enabled lanes only with finite binary16, nearest/ties-even.
 * Reject any enabled channel outside [-65504,65504] or NaN before changing
 * dst. Exact computed zero becomes +0; masked lanes preserve raw words.
 * RU: Заменить включённые каналы конечным binary16, ближайшее/чётное.
 * Отклонить включённый канал вне [-65504,65504] или NaN до изменения
 * dst. Точный вычисленный ноль — +0; маскированные слова неизменны. */
FVM_Result fvm_graphics_half_write(unsigned char *dst,const double *source,unsigned int mask);

#ifdef __cplusplus
}
#endif
#endif

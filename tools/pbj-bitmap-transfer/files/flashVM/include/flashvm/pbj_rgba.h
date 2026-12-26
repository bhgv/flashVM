/* Copyright (c) 2026 bhgv
 * EN: Portable conversion of finite Pixel Bender RGB/RGBA cells to RGBA8.
 * RU: Переносимое преобразование конечных RGB/RGBA-ячеек Pixel Bender в RGBA8.
 */
#ifndef FLASHVM_PBJ_RGBA_H
#define FLASHVM_PBJ_RGBA_H
#include "flashvm/pbj_grid.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Convert sample_count row-major samples with exactly 3 or 4 channels.
 * Finite values are clamped to [0,1] and rounded to the nearest byte, ties
 * upward. RGB samples or opaque targets use alpha 255. Output is straight
 * RGBA, before any BitmapData-specific premultiplication round trip.
 * Require exactly sample_count * channels input cells and sample_count * 4
 * output bytes; buffers must not overlap. On any failure output is unchanged.
 * RU: Преобразовать sample_count отсчётов по строкам с 3 или 4 каналами.
 * Конечные значения ограничиваются [0,1] и округляются до ближайшего байта,
 * половины вверх. RGB либо непрозрачная цель имеют альфу 255. Результат —
 * прямой RGBA, до специфичного для BitmapData округления через альфу.
 * Требовать ровно sample_count * channels входных ячеек и sample_count * 4
 * выходных байтов; буферы не пересекаются. При ошибке выход не изменяется.
 */
FVM_API FVM_Result fvm_pbj_float_rgba8(const float *cells, size_t cell_count,
    size_t sample_count, unsigned int channels, int transparent,
    unsigned char *rgba, size_t rgba_count);

#ifdef __cplusplus
}
#endif
#endif

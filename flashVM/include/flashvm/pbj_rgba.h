/* Copyright (c) 2026 bhgv
 * EN: Portable conversion of finite Pixel Bender RGB/RGBA cells to RGBA8.
 * RU: Переносимое преобразование конечных RGB/RGBA-ячеек Pixel Bender в RGBA8.
 */
#ifndef FLASHVM_PBJ_RGBA_H
#define FLASHVM_PBJ_RGBA_H
#include "flashvm/pbj_grid.h"
#include "flashvm/pbj_filter.h"
#include "flashvm/raster.h"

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


/* EN: Copy a pitched straight RGBA8 image into packed normalized texture
 * cells (the first 1..4 channels in RGBA order). Source length must cover
 * all pixels, but need not include final row padding. Destination cell
 * count must be exact. Positive extents and nonoverlapping buffers required.
 * Invalid shape or capacity leaves cells unchanged; no allocation.
 * RU: Скопировать прямой RGBA8 со строковым шагом в упакованные
 * нормированные ячейки текстуры (первые 1..4 канала в порядке RGBA).
 * Длина источника покрывает все пиксели, без обязательного конечного
 * заполнения строки. Число ячеек точное; размеры положительные;
 * буферы не пересекаются. При неверной форме/ёмкости cells неизменен.
 * Без выделения памяти.
 */
FVM_API FVM_Result fvm_pbj_rgba8_texture(const unsigned char *rgba, size_t rgba_count,
    size_t width, size_t height, size_t stride, unsigned int channels,
    float *cells, size_t cell_count);


/* EN: Convert only the visible rectangular intersection of a packed RGB/RGBA
 * grid into a pitched straight RGBA8 surface. Validate complete capacities
 * and every visible cell before the first write. Uncovered pixels, padding
 * and all bytes on error stay unchanged. A canonical zero region is a no-op;
 * buffers must not overlap. Caller owns storage and execution budget.
 * RU: Преобразовать лишь видимое пересечение упакованной сетки RGB/RGBA
 * в прямой RGBA8 со строковым шагом. Проверить ёмкости и все видимые
 * ячейки до первой записи. Внешние пиксели, заполнение строк и все байты
 * при ошибке неизменны. Нулевая область — нет операции; буферы не
 * пересекаются. Хранилище и бюджет принадлежат вызывающему.
 */
FVM_API FVM_Result fvm_pbj_float_rgba8_region(const float *cells, size_t cell_count,
    size_t grid_width, size_t grid_height, unsigned int channels, int transparent,
    const FVM_PbjFilterRegion *region, FVM_RasterSurface *surface, size_t rgba_count);

#ifdef __cplusplus
}
#endif
#endif

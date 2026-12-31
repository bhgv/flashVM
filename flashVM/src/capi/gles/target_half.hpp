/* Copyright (c) 2026 bhgv
 * EN: Conservative, exact readback for finite half-color GLES targets.
 * RU: Консервативное точное чтение конечных half-целей GLES.
 */
#ifndef FVM_GLES_TARGET_HALF_HPP
#define FVM_GLES_TARGET_HALF_HPP
#include "target.hpp"
#include "flashvm/graphics_texture_half.h"

#define FVM_GLES_FLOAT_COLOR_BYTES (4U * sizeof(float)) /* Native RGBA32F / Машинный RGBA32F. */


/* EN: Check float attachment capability, bounded staging size and direct
 * constant outputs of the current bound program; store expected values in out.
 * No GL names or allocations; false selects CPU. Owner thread.
 * RU: Проверить возможность float-цели, размер копии и прямые константные
 * выходы текущей программы; записать ожидаемые значения в out.
 * Без выделения GL/памяти; false выбирает CPU. Поток владельца. */
bool fvm_gles_half_prepare(const FvmGl *gl, const FvmDrawTarget *target, FvmGlesTarget *out);


/* EN: Expand one packed plane to native floats for upload. Reject enabled
 * negative zero because coverage cannot distinguish untouched and written zero.
 * RU: Развернуть плотную плоскость в машинный float для upload. Отклонить
 * включённый -0: покрытие не различает неизменный и записанный ноль. */
bool fvm_gles_half_expand(const FvmDrawTarget *target, unsigned int slot,
    const unsigned char *original, float *staging);


/* EN: Verify readback against admitted final constants or old texels and
 * compact to exact LE binary16 in the same private buffer. False discards it.
 * RU: Сверить чтение с допущенными константами либо исходным текселем и
 * уплотнить в точный LE binary16 в той же закрытой памяти. False отбрасывает её. */
bool fvm_gles_half_compact(const FvmDrawTarget *target, unsigned int slot,
    const unsigned char *original, const float *expected, unsigned char *staging);

#endif

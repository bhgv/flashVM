/* Copyright (c) 2026 bhgv
 * EN: Renderer-independent ShaderFilter extent geometry.
 * RU: Независимая от рендерера геометрия расширений ShaderFilter.
 */
#ifndef FVM_PBJ_FILTER_H
#define FVM_PBJ_FILTER_H
#include "flashvm/pbj.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_PbjFilterExtensions {
    int32_t left;   /* EN: Left extension; RU: расширение слева. */
    int32_t top;    /* EN: Top extension; RU: расширение сверху. */
    int32_t right;  /* EN: Right extension; RU: расширение справа. */
    int32_t bottom; /* EN: Bottom extension; RU: расширение снизу. */
} FVM_PbjFilterExtensions;

typedef struct FVM_PbjFilterBounds {
    double x;      /* EN: Relative horizontal origin; RU: относительное начало X. */
    double y;      /* EN: Relative vertical origin; RU: относительное начало Y. */
    double width;  /* EN: Extended width; RU: расширенная ширина. */
    double height; /* EN: Extended height; RU: расширенная высота. */
} FVM_PbjFilterBounds;


/* EN: Compute the ShaderFilter rectangle from the whole bitmap dimensions,
 * independent of the source rectangle or shader. Signed extensions may
 * produce negative sizes. Use exact double arithmetic, not signed overflow.
 * Extreme historical 32-bit wrapping is not part of this finite profile.
 * Invalid pointers or zero source dimensions leave out unchanged.
 * RU: Вычислить прямоугольник ShaderFilter из размера целого растра,
 * независимо от исходного прямоугольника и шейдера. Знаковые расширения
 * могут дать отрицательные размеры. Точная арифметика double без знакового
 * переполнения. Исторический 32-битный wrap крайних значений вне профиля.
 * При неверных указателях или нулевых размерах out неизменен.
 */
FVM_API FVM_Result fvm_pbj_filter_bounds(uint32_t width, uint32_t height,
    const FVM_PbjFilterExtensions *extensions, FVM_PbjFilterBounds *out);


/* EN: Visible source window and matching destination origin; an empty region
 * has every field zero. RU: Видимое окно источника и совпадающее начало
 * назначения; пустая область имеет все поля нулевые. */
typedef struct FVM_PbjFilterRegion {
    uint32_t source_x; /* EN: Source column; RU: столбец источника. */
    uint32_t source_y; /* EN: Source row; RU: строка источника. */
    uint32_t dest_x;   /* EN: Destination column; RU: столбец назначения. */
    uint32_t dest_y;   /* EN: Destination row; RU: строка назначения. */
    uint32_t width;    /* EN: Visible columns; RU: видимые столбцы. */
    uint32_t height;   /* EN: Visible rows; RU: видимые строки. */
} FVM_PbjFilterRegion;


/* EN: Clip the whole source translated by signed pixel offsets against a
 * nonempty destination. No memory access and no signed overflow. Invalid
 * dimensions or pointer leave out unchanged.
 * RU: Обрезать целый источник, сдвинутый на знаковые пиксельные смещения,
 * по непустому назначению. Без обращения к памяти растра и переполнения.
 * При неверных размерах или указателе out неизменен.
 */
FVM_API FVM_Result fvm_pbj_filter_region(uint32_t source_width, uint32_t source_height,
    uint32_t dest_width, uint32_t dest_height, int32_t x, int32_t y, FVM_PbjFilterRegion *out);

#ifdef __cplusplus
}
#endif
#endif

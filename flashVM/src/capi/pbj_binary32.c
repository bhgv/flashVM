/* Copyright (c) 2026 bhgv
 * EN: Exact finite PBJ binary32 conversion shared by metadata and CPU IR.
 * RU: Точное преобразование конечного PBJ binary32 для метаданных и CPU IR.
 */

#include <float.h>
#include <limits.h>
#include <math.h>
#include "flashvm/pbj_info.h"

#define PBJ32_WORD_MAX 0xffffffffUL    /* EN: Entire binary32 word; RU: полное слово binary32. */
#define PBJ32_SIGN 0x80000000UL        /* EN: Negative sign bit; RU: отрицательный знак. */
#define PBJ32_EXPONENT 255UL           /* EN: Exponent field mask; RU: маска экспоненты. */
#define PBJ32_FRACTION 0x7fffffUL      /* EN: Fraction bits; RU: биты дроби. */
#define PBJ32_HIDDEN 0x800000UL        /* EN: Implicit leading bit; RU: скрытый ведущий бит. */
#define PBJ32_SHIFT 23                 /* EN: Exponent field start; RU: начало поля экспоненты. */
#define PBJ32_SUB_EXP (-149)           /* EN: Subnormal fraction scale; RU: масштаб субнормальной дроби. */
#define PBJ32_NORMAL_BIAS 150          /* EN: Exponent bias plus fraction bits; RU: смещение и биты дроби. */


/* EN: Convert finite binary32 bits exactly into a sufficiently wide binary
 * double, with no reinterpretation or host-endian assumptions. Return status
 * and publish out only on success.
 * RU: Точно преобразовать конечные биты binary32 в достаточно широкий
 * двоичный double, без aliasing/зависимости от порядка байтов.
 * Вернуть статус и заполнить out только при успехе.
 */
FVM_Result fvm_pbj_binary32_number(unsigned long bits, double *out)
{
    unsigned long fraction;
    unsigned int exponent;
    double number;

    if (out == NULL) {
        return FVM_INVALID_ARGUMENT;
    }
#if ULONG_MAX > PBJ32_WORD_MAX
    if (bits > PBJ32_WORD_MAX) {
        return FVM_INVALID_ARGUMENT;
    }
#endif
    if (FLT_RADIX != 2 || DBL_MANT_DIG < 24 || DBL_MAX_EXP < 128 ||
        DBL_MIN_EXP > PBJ32_SUB_EXP) {
        return FVM_UNSUPPORTED;
    }
    exponent = (unsigned int)((bits >> PBJ32_SHIFT) & PBJ32_EXPONENT);
    fraction = bits & PBJ32_FRACTION;
    if (exponent == PBJ32_EXPONENT) {
        return FVM_UNSUPPORTED;
    }
    if (exponent == 0) {
        number = ldexp((double)fraction, PBJ32_SUB_EXP);
    } else {
        number = ldexp((double)(fraction | PBJ32_HIDDEN),
                       (int)exponent - PBJ32_NORMAL_BIAS);
    }
    if (bits & PBJ32_SIGN) {
        number = -number;
    }
    *out = number;
    return FVM_OK;
}

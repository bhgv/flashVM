/* Copyright (c) 2026 bhgv
 * EN: VM-neutral conversion to and from the low 32 bits of a Number.
 * RU: Общее для VM преобразование числа в младшие 32 бита и обратно.
 */
#ifndef FVM_CORE_NUMERIC_WORDS_HPP
#define FVM_CORE_NUMERIC_WORDS_HPP
#include "numeric_constants.h"
#include <cmath>
#include <limits>


/* EN: Truncate value toward zero and return its unsigned residue modulo 2^32.
 * RU: Усечь value к нулю и вернуть беззнаковый остаток по модулю 2^32. */
inline unsigned long fvm_numeric_word(double value)
{
    if (value != value || value == std::numeric_limits<double>::infinity() ||
        value == -std::numeric_limits<double>::infinity())
    {
        return 0;
    }
    value = value < 0 ? std::ceil(value) : std::floor(value);
    value = std::fmod(value, FVM_UINT32_MODULUS);
    return (unsigned long)(value < 0 ? value + FVM_UINT32_MODULUS : value);
}


/* EN: Interpret the low 32 bits of value as signed, independent of host long width.
 * RU: Интерпретировать младшие 32 бита value как знаковое число независимо от long. */
inline double fvm_numeric_signed_word(unsigned long value)
{
    value &= FVM_UINT32_MASK;
    return value >= FVM_UINT32_SIGN_BIT ? (double)value - FVM_UINT32_MODULUS : (double)value;
}
#endif

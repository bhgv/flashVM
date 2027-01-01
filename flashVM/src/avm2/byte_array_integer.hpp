/* Copyright (c) 2027 bhgv
 * EN: Strict integral Number checks for native ByteArray calls without coercion.
 * RU: Строгая проверка целых Number без приведения для нативных вызовов ByteArray.
 */
#ifndef FVM_AVM2_BYTE_ARRAY_INTEGER_HPP
#define FVM_AVM2_BYTE_ARRAY_INTEGER_HPP
#include "flashvm/value.h"
#include "../core/numeric_constants.h"
#include <cmath>
#include <stdint.h>

namespace fvm_avm2
{


/* EN: Convert an exact Number to its 32-bit pattern for an integral
 * field or byte count. Reject non-finite, out-of-range and fractional inputs.
 * RU: Преобразовать точный Number в 32 бита поля или длины. Отклонить
 * неконечные, выходящие из диапазона и дробные значения. */
inline bool exact_byte_integer(const FVM_Value &value, bool signed_word, uint32_t &bits)
{
    if (value.type != FVM_VALUE_NUMBER)
    {
        return false;
    }
    const double n = value.number;
    if (!(n >= (signed_word ? FVM_INT32_MIN_NUMBER : 0.0) &&
        n <= (signed_word ? FVM_INT32_MAX_NUMBER : FVM_UINT32_MAX_NUMBER) && std::floor(n) == n))
    {
        return false;
    }
    bits = static_cast<uint32_t>(n < 0 ? n+FVM_UINT32_MODULUS : n);
    return true;
}
}
#endif

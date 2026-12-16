/* Copyright (c) 2026 bhgv
 * EN: Check the target's byte and floating-point layout for portable FIR objects.
 * RU: Проверить раскладку байтов и вещественных чисел для переносимых объектов FIR.
 */
#ifndef FIR_TARGET_H
#define FIR_TARGET_H


/* SWO is an octet format. Numeric lowering stores i32 in a normal C int and
 * the object backend writes IEEE binary64 bits; reject incompatible targets. */
#include <limits.h>
#include <float.h>

#if CHAR_BIT != 8 || INT_MAX < 2147483647
#error "FIR requires 8-bit bytes and at least 32-bit int"
#endif
#if FLT_RADIX != 2 || DBL_MANT_DIG != 53 || DBL_MAX_EXP != 1024
#error "FIR SWO requires an IEEE binary64 double target"
#endif

/* Reject known mixed-word-order targets: memcpy into uint64_t would swap words. */
#if defined(__FLOAT_WORD_ORDER__) && defined(__BYTE_ORDER__)
#if __FLOAT_WORD_ORDER__ != __BYTE_ORDER__
#error "FIR SWO requires matching floating/integer word order"
#endif
#endif

/* EN: Ensure copying a binary64 payload reads exactly eight bytes.
 * RU: Проверить, что копирование числа binary64 читает ровно восемь байтов. */
typedef char FirDoubleMustBeEightBytes[(sizeof(double) == 8) ? 1 : -1];


#endif

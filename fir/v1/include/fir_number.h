/* Copyright (c) 2026 bhgv
 * EN: Parse FIR and AS3 numeric constants with a portable hexadecimal integer path.
 * RU: Разбирать числа FIR и AS3 с переносимым преобразованием целых hex.
 */
#ifndef FIR_NUMBER_H
#define FIR_NUMBER_H
#include <float.h>
#include <stdint.h>
#include <stdlib.h>


/* EN: Convert one ASCII hex digit, returning -1 for any other byte.
 * RU: Преобразовать цифру hex ASCII, вернуть -1 для любого другого байта. */
static inline int fir_hex_digit(char byte)
{
    if (byte >= '0' && byte <= '9')
    {
        return byte - '0';
    }
    if (byte >= 'a' && byte <= 'f')
    {
        return byte - 'a' + 10;
    }
    return byte >= 'A' && byte <= 'F' ? byte - 'A' + 10 : -1;
}


/* EN: Parse a bounded signed integer in hexadecimal or delegate decimal
 * conversion to strtod. Return the rounded value and the first unconsumed byte.
 * Hex input needs no hex support in the host's decimal conversion library.
 * RU: Разобрать ограниченное целое со знаком в hex или передать десятичное
 * число в strtod. Вернуть округлённое значение и позицию первого непрочитанного байта.
 * Для hex не требуется его поддержка десятичной библиотекой хоста. */
static inline double fir_parse_number(const char *text, char **end)
{
    const int negative = *text == '-';
    const char *part = text + (negative || *text == '+');
    if (part[0] != '0' || (part[1] != 'x' && part[1] != 'X'))
    {
        return strtod(text, end);
    }
    part += 2;
    if (fir_hex_digit(*part) < 0)
    {
        *end = (char *)text;
        return 0;
    }

    uint64_t mantissa = 0;
    int bits = 0;
    int guard = 0, sticky = 0;
    for (int digit = fir_hex_digit(*part); digit >= 0; digit = fir_hex_digit(*++part))
    {
        for (unsigned mask = 8; mask; mask >>= 1)
        {
            const int bit = (digit & (int)mask) != 0;
            if (bits < DBL_MANT_DIG)
            {
                mantissa = (mantissa << 1) | (unsigned)bit;
            }
            else if (bits == DBL_MANT_DIG)
            {
                guard = bit;
            }
            else
            {
                sticky = sticky || bit;
            }
            if (mantissa)
            {
                ++bits;
            }
        }
    }
    if (guard && (sticky || (mantissa & UINT64_C(1))))
    {
        ++mantissa;
    }
    *end = (char *)part;
    double value = (double)mantissa;
    for (int position = DBL_MANT_DIG; position < bits; ++position)
    {
        value *= 2.0;
    }
    return negative ? -value : value;
}
#endif

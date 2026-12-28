/* Copyright (c) 2026 bhgv
 * EN: Locale-independent bounded PLY numeric scalar conversion.
 * RU: Ограниченное преобразование чисел PLY независимо от локали.
 */
#include "ply_private.h"
#include "text_decimal.h"
#include <float.h>
#include <math.h>


/* EN/RU: Body ASCII separators / Разделители тела ASCII. */
static int space(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}


/* EN: Consume one ASCII numeric token, not past the borrowed input.
 * RU: Прочитать числовой ASCII-токен не за пределами входа. */
static PlySpan token(PlyCursor *cursor)
{
    PlySpan span;
    while (cursor->pos < cursor->size && space(cursor->data[cursor->pos])) {
        ++cursor->pos;
    }
    span.data = cursor->data + cursor->pos;
    span.size = 0;
    while (cursor->pos < cursor->size && !space(cursor->data[cursor->pos])) {
        ++cursor->pos;
        ++span.size;
    }
    return span;
}


/* EN/RU: Contract/Договор — ply_private.h. */
int modelio_ply_unsigned(PlySpan span, size_t maximum, size_t *out)
{
    size_t i = 0;
    size_t value = 0;
    if (span.size && span.data[0] == '+') {
        ++i;
    }
    if (i == span.size) {
        return 0;
    }
    for (; i < span.size; ++i) {
        unsigned digit;
        if (span.data[i] < '0' || span.data[i] > '9') {
            return 0;
        }
        digit = span.data[i] - '0';
        if (digit > maximum || value > (maximum - digit) / 10u) {
            return 0;
        }
        value = value * 10u + digit;
    }
    *out = value;
    return 1;
}


/* EN/RU: Contract/Договор — ply_private.h. */
int modelio_ply_integer_type(PlyScalar type)
{
    return type >= PLY_I8 && type <= PLY_U32;
}


/* EN: Read 1/2/4/8 explicitly endian-ordered bytes into a uint64.
 * RU: Прочитать 1/2/4/8 байт явно заданного порядка в uint64. */
static int bits(PlyCursor *cursor, unsigned bytes, uint64_t *out)
{
    unsigned i;
    uint64_t value = 0;
    if (bytes > cursor->size - cursor->pos) {
        return 0;
    }
    for (i = 0; i < bytes; ++i) {
        unsigned shift = cursor->format == PLY_LE ? i * 8u : (bytes - 1u - i) * 8u;
        value |= (uint64_t)cursor->data[cursor->pos + i] << shift;
    }
    cursor->pos += bytes;
    *out = value;
    return 1;
}


/* EN/RU: Contract/Договор — ply_private.h. */
int modelio_ply_integer(PlyCursor *cursor, PlyScalar type, size_t *out)
{
    unsigned bytes;
    size_t maximum;
    uint64_t value;
    switch (type) {
        case PLY_I8:
            bytes = 1u;
            maximum = 127u;
            break;
        case PLY_U8:
            bytes = 1u;
            maximum = 255u;
            break;
        case PLY_I16:
            bytes = 2u;
            maximum = 32767u;
            break;
        case PLY_U16:
            bytes = 2u;
            maximum = 65535u;
            break;
        case PLY_I32:
            bytes = 4u;
            maximum = 2147483647UL;
            break;
        case PLY_U32:
            bytes = 4u;
            maximum = 4294967295UL;
            break;
        default:
            return 0;
    }
    if (cursor->format == PLY_ASCII) {
        return modelio_ply_unsigned(token(cursor), maximum, out);
    }
    if (!bits(cursor, bytes, &value) || value > maximum) {
        return 0;
    }
    *out = (size_t)value;
    return 1;
}


/* EN: Decode IEEE float bits without type-punning; convert to finite float.
 * Reject NaN/Inf and values outside the stored float range; preserve -0.
 * RU: Декодировать IEEE без type-punning, преобразовать в конечный float.
 * Отклонить NaN/Inf и выход за диапазон float; сохранить -0. */
static int binary_real(PlyCursor *cursor, PlyScalar type, float *out)
{
    uint64_t value;
    uint64_t fraction;
    unsigned exponent;
    unsigned fraction_bits;
    unsigned exponent_max;
    int bias;
    int negative;
    double real;
    if (type == PLY_F32) {
        fraction_bits = 23u;
        exponent_max = 255u;
        bias = 127;
        if (!bits(cursor, 4u, &value)) {
            return 0;
        }
        negative = !!(value & (UINT64_C(1) << 31u));
    } else {
        fraction_bits = 52u;
        exponent_max = 2047u;
        bias = 1023;
        if (!bits(cursor, 8u, &value)) {
            return 0;
        }
        negative = !!(value & (UINT64_C(1) << 63u));
    }
    exponent = (unsigned)((value >> fraction_bits) & exponent_max);
    fraction = value & ((UINT64_C(1) << fraction_bits) - 1u);
    if (exponent == exponent_max) {
        return 0;
    }
    if (exponent) {
        fraction |= UINT64_C(1) << fraction_bits;
        real = ldexp((double)fraction, (int)exponent - bias - (int)fraction_bits);
    } else {
        real = ldexp((double)fraction, 1 - bias - (int)fraction_bits);
    }
    if (!isfinite(real) || real > FLT_MAX) {
        return 0;
    }
    *out = negative ? -(float)real : (float)real;
    return 1;
}


/* EN/RU: Contract/Договор — ply_private.h. */
int modelio_ply_real(PlyCursor *cursor, PlyScalar type, float *out)
{
    if (type != PLY_F32 && type != PLY_F64) {
        return 0;
    }
    if (cursor->format == PLY_ASCII) {
        PlySpan span = token(cursor);
        return modelio_text_parse_float(span.data, span.size, out);
    }
    return binary_real(cursor, type, out);
}


/* EN/RU: Contract/Договор — ply_private.h. */
int modelio_ply_end(PlyCursor *cursor)
{
    if (cursor->format == PLY_ASCII) {
        while (cursor->pos < cursor->size && space(cursor->data[cursor->pos])) {
            ++cursor->pos;
        }
    }
    return cursor->pos == cursor->size;
}

/* Copyright (c) 2026 bhgv
 * EN: Shared locale-independent decimal coordinates for STL and OBJ.
 * RU: Общие десятичные координаты STL и OBJ, независимые от локали.
 */
#include "text_decimal.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MODELIO_STL_NUMBER_BYTES 80u
#define MODELIO_STL_EXP_LIMIT 400
#define PRINT_DECIMALS 9u

static int digit(unsigned char c)
{
    return c >= '0' && c <= '9';
}

/* EN: Parse an optional exponent at p..n after the mantissa. Advance *p,
 * output signed exponent, and reject an empty or excessively large exponent.
 * RU: Разобрать необязательную степень в p..n после мантиссы; переместить
 * *p, вернуть знаковую степень, отклонить пустую или чрезмерную степень.
 */
static int decimal_exponent(const unsigned char *t, size_t n, size_t *p, int *out)
{
    int sign = 1;
    int value = 0;
    *out = 0;
    if (*p == n || (t[*p] != 'e' && t[*p] != 'E')) {
        return 1;
    }
    ++*p;
    if (*p < n && (t[*p] == '+' || t[*p] == '-')) {
        if (t[*p] == '-') {
            sign = -1;
        }
        ++*p;
    }
    if (*p == n || !digit(t[*p])) {
        return 0;
    }
    while (*p < n && digit(t[*p])) {
        value = value * 10 + (t[*p] - '0');
        if (value > MODELIO_STL_EXP_LIMIT) {
            return 0;
        }
        ++*p;
    }
    *out = sign * value;
    return 1;
}


/* EN: Parse a bounded decimal token from the span into output without using locale.
 * Reject missing digits, extra characters, nonfinite results and float overflow.
 * RU: Разобрать ограниченное десятичное число из диапазона в output без локали.
 * Отклонить отсутствие цифр, лишние символы, неконечность и переполнение float.
 */
int modelio_text_parse_float(const unsigned char *t, size_t n, float *output)
{
    size_t p = 0;
    int digits = 0;
    int fraction = 0;
    int negative = 0;
    int exponent;
    double mantissa = 0.0;
    double value;
    if (n == 0 || n > MODELIO_STL_NUMBER_BYTES) {
        return 0;
    }
    if (t[p] == '+' || t[p] == '-') {
        negative = t[p] == '-';
        ++p;
    }
    while (p < n && digit(t[p])) {
        mantissa = mantissa * 10.0 + (t[p++] - '0');
        ++digits;
    }
    if (p < n && t[p] == '.') {
        ++p;
        while (p < n && digit(t[p])) {
            mantissa = mantissa * 10.0 + (t[p++] - '0');
            ++fraction;
            ++digits;
        }
    }
    if (digits == 0 || !decimal_exponent(t, n, &p, &exponent) || p != n) {
        return 0;
    }
    exponent -= fraction;
    if (mantissa == 0.0) {
        value = 0.0;
    } else {
        value = mantissa * pow(10.0, (double)exponent);
    }
    /* Reject overflow before casting; tiny finite values can round to zero. */
    if (!isfinite(value) || value > FLT_MAX) {
        return 0;
    }
    *output = (float)(negative ? -value : value);
    return 1;
}



/* EN: Normalize the decimal separator without changing process locale.
 * RU: Нормализовать разделитель без смены локали процесса.
 */
int modelio_text_format_float(float value, char output[MODELIO_TEXT_FLOAT_BYTES])
{
    char text[MODELIO_TEXT_FLOAT_BYTES];
    const char *e;
    const char *fraction;
    size_t prefix;
    size_t i;
    size_t tail;
    int n;
    if (!isfinite(value)) {
        return 0;
    }
    n = snprintf(text, sizeof(text), "%.*e", (int)PRINT_DECIMALS, (double)value);
    if (n <= 0 || (size_t)n >= sizeof(text)) {
        return 0;
    }
    prefix = text[0] == '-' || text[0] == '+' ? 2u : 1u;
    e = strrchr(text, 'e');
    if (e == NULL || (size_t)(e - text) <= prefix + PRINT_DECIMALS) {
        return 0;
    }
    fraction = e - PRINT_DECIMALS;
    for (i = 0; i < PRINT_DECIMALS; ++i) {
        if (!digit((unsigned char)fraction[i])) {
            return 0;
        }
    }
    if (!digit((unsigned char)text[prefix - 1])) {
        return 0;
    }
    tail = strlen(e);
    if (prefix + 1 + PRINT_DECIMALS + tail >= MODELIO_TEXT_FLOAT_BYTES) {
        return 0;
    }
    memcpy(output, text, prefix);
    output[prefix] = '.';
    memcpy(output + prefix + 1, fraction, PRINT_DECIMALS);
    memcpy(output + prefix + 1 + PRINT_DECIMALS, e, tail + 1);
    return 1;
}

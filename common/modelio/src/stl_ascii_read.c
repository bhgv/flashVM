/* Copyright (c) 2026 bhgv
 * EN: Strict bounded ASCII STL scanner, numeric parser and transactional decoder.
 * RU: Ограниченный сканер ASCII STL, разбор чисел и транзакционное чтение.
 */
#include "stl_internal.h"
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MODELIO_STL_NUMBER_BYTES 80u  /* Limit of numeric token / предел длины числа. */
#define MODELIO_STL_EXP_LIMIT 400    /* Bound decimal exponent magnitude / предел степени. */


/* EN: Cursor over borrowed text; no NUL terminator is required.
 * RU: Курсор заимствованного текста; завершающий NUL не требуется.
 */
typedef struct scanner {
    const unsigned char *data;  /* Input / вход. */
    size_t size;                /* Input length / длина. */
    size_t pos;                 /* Read offset / позиция. */
} scanner;


/* EN: Test whether c is ASCII whitespace.
 * RU: Проверить, является ли c пробельным символом ASCII.
 */
static int space(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' ||
        c == '\v' || c == '\f';
}


/* EN: Test whether c is an ASCII digit.
 * RU: Проверить, является ли c цифрой ASCII.
 */
static int digit(unsigned char c)
{
    return c >= '0' && c <= '9';
}


/* EN: Advance s past ASCII whitespace, never beyond the borrowed span.
 * RU: Продвинуть s за пробельные символы, не выходя за вход.
 */
static void skip_space(scanner *s)
{
    while (s->pos < s->size && space(s->data[s->pos])) {
        ++s->pos;
    }
}


/* EN: Read a contiguous token into borrowed pointer start and length n.
 * RU: Получить заимствованный указатель start и длину n следующего токена.
 */
static void token(scanner *s, const unsigned char **start, size_t *n)
{
    size_t begin;
    skip_space(s);
    begin = s->pos;
    while (s->pos < s->size && !space(s->data[s->pos])) {
        ++s->pos;
    }
    *start = s->data + begin;
    *n = s->pos - begin;
}


/* EN: Match the next token against word. Cursor remains advanced on failure.
 * RU: Сравнить следующий токен с word; курсор продвинут даже при ошибке.
 */
static int word(scanner *s, const char *expected)
{
    const unsigned char *start;
    size_t length;
    token(s, &start, &length);
    return length == strlen(expected) && memcmp(start, expected, length) == 0;
}


/* EN: Skip an optional printable ASCII solid name up to CR/LF or EOF.
 * RU: Пропустить необязательное печатное имя solid до CR/LF или EOF.
 */
static int skip_name(scanner *s)
{
    while (s->pos < s->size && s->data[s->pos] != '\n' && s->data[s->pos] != '\r') {
        unsigned char c = s->data[s->pos++];
        if ((c < 32 && c != '\t') || c > 126) {
            return 0;
        }
    }
    return 1;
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


/* EN: Parse a bounded STL decimal token from s into output without using locale.
 * Reject missing digits, extra characters, nonfinite results and float overflow.
 * RU: Разобрать ограниченное десятичное число из s в output без локали.
 * Отклонить отсутствие цифр, лишние символы, неконечность и переполнение float.
 */
static int number(scanner *s, float *output)
{
    const unsigned char *t;
    size_t n;
    size_t p = 0;
    int digits = 0;
    int fraction = 0;
    int negative = 0;
    int exponent;
    double mantissa = 0.0;
    double value;
    token(s, &t, &n);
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


/* EN: Read three coordinate components from s into writable xyz.
 * RU: Прочитать три координаты из s в доступный для записи xyz.
 */
static int vector(scanner *s, float xyz[3])
{
    unsigned axis;
    for (axis = 0; axis < 3; ++axis) {
        if (!number(s, &xyz[axis])) {
            return 0;
        }
    }
    return 1;
}


/* EN: Read one facet after the facet token into triangle.
 * RU: Прочитать грань после токена facet в triangle.
 */
static int facet(scanner *s, modelio_stl_triangle *triangle)
{
    unsigned i;
    if (!word(s, "normal") || !vector(s, triangle->normal) ||
        !word(s, "outer") || !word(s, "loop")) {
        return 0;
    }
    for (i = 0; i < 3; ++i) {
        if (!word(s, "vertex") || !vector(s, triangle->position[i])) {
            return 0;
        }
    }
    return word(s, "endloop") && word(s, "endfacet");
}


/* EN: Validate one solid. With result NULL, count only; otherwise write
 * up to limit facets into caller storage. Set count only on complete success.
 * RU: Проверить одно тело solid. При result=NULL только подсчитать;
 * иначе заполнить до limit граней. Записать count только при полном успехе.
 */
static modelio_stl_status scan_solid(scanner *s, size_t limit,
    modelio_stl_triangle *result, size_t *count)
{
    size_t n = 0;
    if (!word(s, "solid") || !skip_name(s)) {
        return MODELIO_STL_MALFORMED;
    }
    for (;;) {
        modelio_stl_triangle triangle;
        const unsigned char *start;
        size_t length;
        token(s, &start, &length);
        if (length == sizeof("endsolid") - 1 &&
            memcmp(start, "endsolid", length) == 0) {
            if (!skip_name(s)) {
                return MODELIO_STL_MALFORMED;
            }
            skip_space(s);
            if (s->pos != s->size) {
                return MODELIO_STL_MALFORMED;
            }
            *count = n;
            return MODELIO_STL_OK;
        }
        if (length != sizeof("facet") - 1 || memcmp(start, "facet", length) != 0) {
            return MODELIO_STL_MALFORMED;
        }
        if (n >= limit) {
            return MODELIO_STL_LIMIT;
        }
        if (!facet(s, &triangle)) {
            return MODELIO_STL_MALFORMED;
        }
        if (result != NULL) {
            result[n] = triangle;
        }
        ++n;
    }
}


/* EN: Validate borrowed text, allocate an exact-size array within limit,
 * then decode again; outputs are not changed on errors.
 * RU: Проверить заимствованный текст, выделить точный массив в пределах limit,
 * затем разобрать повторно; не менять результаты при ошибках.
 */
modelio_stl_status modelio_stl_ascii_decode(const unsigned char *data,
    size_t size, size_t limit, modelio_stl_triangle **out, size_t *count)
{
    scanner s;
    modelio_stl_triangle *result = NULL;
    modelio_stl_status status;
    size_t n;
    size_t written;
    s.data = data;
    s.size = size;
    s.pos = 0;
    status = scan_solid(&s, limit, NULL, &n);
    if (status != MODELIO_STL_OK) {
        return status;
    }
    if (n > SIZE_MAX / sizeof(*result)) {
        return MODELIO_STL_LIMIT;
    }
    if (n != 0) {
        result = (modelio_stl_triangle *)malloc(n * sizeof(*result));
        if (result == NULL) {
            return MODELIO_STL_MEMORY;
        }
        s.pos = 0;
        status = scan_solid(&s, n, result, &written);
        if (status != MODELIO_STL_OK || written != n) {
            free(result);
            return status != MODELIO_STL_OK ? status : MODELIO_STL_MALFORMED;
        }
    }
    *out = result;
    *count = n;
    return MODELIO_STL_OK;
}

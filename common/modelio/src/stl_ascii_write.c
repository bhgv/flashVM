/* Copyright (c) 2026 bhgv
 * EN: Deterministic ASCII STL encoder with bounded output and decimal normalization.
 * RU: Детерминированная запись ASCII STL с лимитом вывода и нормализацией дробной точки.
 */
#include "stl_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODELIO_STL_PRINT_DECIMALS 9u    /* Fractional digits in scientific format / знаки. */
#define MODELIO_STL_PRINT_BUFFER 64u     /* Local snprintf capacity / ёмкость строки числа. */


/* EN: Counting or writing cursor; never exceeds capacity.
 * RU: Курсор подсчёта или записи, не превышает capacity.
 */
typedef struct writer {
    unsigned char *data;  /* NULL for counting / NULL для подсчёта. */
    size_t capacity;      /* Byte limit / предел байтов. */
    size_t size;          /* Written count / записано байтов. */
} writer;


/* EN: Append size borrowed bytes from data, or count them if w has no buffer.
 * Return zero if no capacity remains.
 * RU: Добавить size байт data, либо подсчитать их без буфера w.
 * Ноль, если ёмкости недостаточно.
 */
static int append(writer *w, const char *data, size_t size)
{
    if (size > w->capacity - w->size) {
        return 0;
    }
    if (w->data != NULL) {
        memcpy(w->data + w->size, data, size);
    }
    w->size += size;
    return 1;
}


/* EN: Append a NUL-terminated constant without its terminator.
 * RU: Добавить строковую константу без завершающего NUL.
 */
static int literal(writer *w, const char *text)
{
    return append(w, text, strlen(text));
}


/* EN: Write finite float value in locale-independent decimal scientific form.
 * snprintf supplies rounding; normalize the decimal separator by taking the
 * leading sign/digit and the fixed number of digits immediately before e.
 * RU: Записать конечное value в десятичной научной записи независимо от локали.
 * snprintf округляет; отделитель нормализуется по знаку/цифре и фиксированному
 * числу цифр прямо перед e.
 */
static modelio_stl_status number(writer *w, float value)
{
    char text[MODELIO_STL_PRINT_BUFFER];
    const char *e;
    const char *fraction;
    size_t prefix;
    size_t i;
    int n;
    if (!isfinite(value)) {
        return MODELIO_STL_MALFORMED;
    }
    n = snprintf(text, sizeof(text), "%.*e",
        (int)MODELIO_STL_PRINT_DECIMALS, (double)value);
    if (n <= 0 || (size_t)n >= sizeof(text)) {
        return MODELIO_STL_UNSUPPORTED;
    }
    prefix = text[0] == '-' || text[0] == '+' ? 2u : 1u;
    /* Search backwards so a locale's decimal separator cannot be confused
     * with the exponent marker. */
    e = strrchr(text, 'e');
    if (e == NULL || (size_t)(e - text) <= prefix + MODELIO_STL_PRINT_DECIMALS) {
        return MODELIO_STL_UNSUPPORTED;
    }
    fraction = e - MODELIO_STL_PRINT_DECIMALS;
    for (i = 0; i < MODELIO_STL_PRINT_DECIMALS; ++i) {
        if (fraction[i] < '0' || fraction[i] > '9') {
            return MODELIO_STL_UNSUPPORTED;
        }
    }
    if (text[prefix - 1] < '0' || text[prefix - 1] > '9') {
        return MODELIO_STL_UNSUPPORTED;
    }
    if (!append(w, text, prefix) || !literal(w, ".") ||
        !append(w, fraction, MODELIO_STL_PRINT_DECIMALS) || !literal(w, e)) {
        return MODELIO_STL_LIMIT;
    }
    return MODELIO_STL_OK;
}


/* EN: Write three xyz components after prefix, followed by newline.
 * Return limit or invalid-coordinate errors.
 * RU: Записать три xyz после prefix и перевод строки;
 * вернуть ошибку лимита или координаты.
 */
static modelio_stl_status vector(writer *w, const char *prefix, const float xyz[3])
{
    unsigned i;
    if (!literal(w, prefix)) {
        return MODELIO_STL_LIMIT;
    }
    for (i = 0; i < 3; ++i) {
        modelio_stl_status status;
        if (i != 0 && !literal(w, " ")) {
            return MODELIO_STL_LIMIT;
        }
        status = number(w, xyz[i]);
        if (status != MODELIO_STL_OK) {
            return status;
        }
    }
    return literal(w, "\n") ? MODELIO_STL_OK : MODELIO_STL_LIMIT;
}


/* EN: Write a borrowed triangle to w using the canonical ASCII facet grammar.
 * RU: Записать заимствованную грань в w по канонической грамматике ASCII.
 */
static modelio_stl_status facet(writer *w, const modelio_stl_triangle *triangle)
{
    unsigned i;
    modelio_stl_status status = vector(w, "  facet normal ", triangle->normal);
    if (status != MODELIO_STL_OK) {
        return status;
    }
    if (!literal(w, "    outer loop\n")) {
        return MODELIO_STL_LIMIT;
    }
    for (i = 0; i < 3; ++i) {
        status = vector(w, "      vertex ", triangle->position[i]);
        if (status != MODELIO_STL_OK) {
            return status;
        }
    }
    return literal(w, "    endloop\n  endfacet\n") ? MODELIO_STL_OK : MODELIO_STL_LIMIT;
}


/* EN: Count or write count triangles in a single named solid to w.
 * RU: Подсчитать или записать count граней в одном именованном теле в w.
 */
static modelio_stl_status solid(writer *w, const modelio_stl_triangle *triangles,
    size_t count)
{
    size_t i;
    if (!literal(w, "solid modelio\n")) {
        return MODELIO_STL_LIMIT;
    }
    for (i = 0; i < count; ++i) {
        modelio_stl_status status = facet(w, &triangles[i]);
        if (status != MODELIO_STL_OK) {
            return status;
        }
    }
    return literal(w, "endsolid modelio\n") ? MODELIO_STL_OK : MODELIO_STL_LIMIT;
}


/* EN: Measure the encoding, allocate exactly the required bytes within limit,
 * then write to the new buffer. Transfer *out and *size on success only.
 * RU: Подсчитать размер, выделить ровно необходимые байты в пределах limit,
 * затем записать результат. Передать *out и *size только при успехе.
 */
modelio_stl_status modelio_stl_ascii_encode(const modelio_stl_triangle *triangles,
    size_t count, size_t limit, void **out, size_t *size)
{
    writer w;
    modelio_stl_status status;
    w.data = NULL;
    w.capacity = limit;
    w.size = 0;
    status = solid(&w, triangles, count);
    if (status != MODELIO_STL_OK) {
        return status;
    }
    w.capacity = w.size;
    w.data = (unsigned char *)malloc(w.capacity);
    if (w.data == NULL) {
        return MODELIO_STL_MEMORY;
    }
    w.size = 0;
    status = solid(&w, triangles, count);
    if (status != MODELIO_STL_OK || w.size != w.capacity) {
        free(w.data);
        return status != MODELIO_STL_OK ? status : MODELIO_STL_UNSUPPORTED;
    }
    *out = w.data;
    *size = w.size;
    return MODELIO_STL_OK;
}

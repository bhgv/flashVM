/* Copyright (c) 2026 bhgv
 * EN: Native ASCII/binary STL roundtrip, independent wire bytes and error tests.
 * RU: Нативная проверка чтения/записи ASCII/binary STL, байтов формата и ошибок.
 */
#include "modelio/stl.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>


/* EN: Compare each component including negative zero; no padding assumptions.
 * RU: Сравнить каждую компоненту, включая отрицательный ноль; без учёта padding.
 */
static int same_float(float a, float b)
{
    return a == b && (a != 0.0f || !!signbit(a) == !!signbit(b));
}


/* EN: Compare two borrowed facets, returning nonzero if all components match.
 * RU: Сравнить две заимствованные грани; ненулевой ответ при полном совпадении.
 */
static int equal(const modelio_stl_triangle *a, const modelio_stl_triangle *b)
{
    unsigned v;
    unsigned axis;
    for (axis = 0; axis < 3; ++axis) {
        if (!same_float(a->normal[axis], b->normal[axis])) {
            return 0;
        }
    }
    for (v = 0; v < 3; ++v) {
        for (axis = 0; axis < 3; ++axis) {
            if (!same_float(a->position[v][axis], b->position[v][axis])) {
                return 0;
            }
        }
    }
    return 1;
}


/* EN: Exercise both encodings and automatic detection, preserving coordinates.
 * RU: Проверить оба формата и автоопределение с сохранением координат.
 */
static int roundtrip(modelio_stl_format format)
{
    const modelio_stl_triangle source = {
        {0.0f, -0.0f, 1.0f},
        {{1.25f, -2.0f, FLT_MIN}, {FLT_MAX, -FLT_MAX, 0.0f}, {1e-40f, 0.0f, 1.0f}}
    };
    void *encoded = NULL;
    modelio_stl_triangle *decoded = NULL;
    size_t size = 0;
    size_t count = 0;
    int ok;
    if (modelio_stl_encode(&source, 1, format, 2048, &encoded, &size) != MODELIO_STL_OK) {
        return 0;
    }
    ok = modelio_stl_decode(encoded, size, MODELIO_STL_AUTO, 1,
        &decoded, &count) == MODELIO_STL_OK && count == 1 && equal(&source, decoded);
    if (format == MODELIO_STL_BINARY) {
        const unsigned char *bytes = (const unsigned char *)encoded;
        ok = ok && size == 134 && bytes[80] == 1 && bytes[81] == 0 &&
            bytes[92] == 0 && bytes[93] == 0 && bytes[94] == 128 && bytes[95] == 63;
    }
    modelio_stl_free(decoded);
    modelio_stl_free(encoded);
    return ok;
}


/* EN: Test decoder failure and require unchanged sentinel outputs.
 * RU: Проверить ошибку чтения и неизменность сигнальных результатов.
 */
static int decode_error(const void *data, size_t size, modelio_stl_format format,
    size_t limit, modelio_stl_status expected)
{
    modelio_stl_triangle sentinel;
    modelio_stl_triangle *decoded = &sentinel;
    size_t count = 93;
    return modelio_stl_decode(data, size, format, limit, &decoded, &count) == expected &&
        decoded == &sentinel && count == 93;
}


/* EN: Test encoder failure and require unchanged sentinel outputs.
 * RU: Проверить ошибку записи и неизменность сигнальных результатов.
 */
static int encode_error(const modelio_stl_triangle *mesh, size_t count,
    modelio_stl_format format, size_t limit, modelio_stl_status expected)
{
    char sentinel;
    void *encoded = &sentinel;
    size_t size = 93;
    return modelio_stl_encode(mesh, count, format, limit, &encoded, &size) == expected &&
        encoded == &sentinel && size == 93;
}


/* EN: Decode independent textual content and reject invalid/truncated STL.
 * RU: Прочитать независимый текст и отклонить неверный/неполный STL.
 */
static int ascii_cases(void)
{
    const char valid[] = "solid source\r\n facet normal 0 0 +1E0\n outer loop\n"
        "vertex .5 -2.5e+0 0\nvertex 0 1. 0\nvertex 1 0 0\n"
        "endloop\nendfacet\nendsolid source\n";
    const char bad_number[] = "solid test\nfacet normal 0 0 nan\nendsolid\n";
    const char bad_extra[] = "solid test\nendsolid\nextra";
    const char bad_exponent[] = "solid test\nfacet normal 1e+ 0 0\nendsolid\n";
    const char too_large[] = "solid test\nfacet normal 1e300 0 0\nendsolid\n";
    modelio_stl_triangle *decoded = NULL;
    size_t count = 0;
    int ok = modelio_stl_decode(valid, sizeof(valid) - 1, MODELIO_STL_ASCII,
        1, &decoded, &count) == MODELIO_STL_OK && count == 1 &&
        decoded->normal[2] == 1.0f && decoded->position[0][0] == 0.5f &&
        decoded->position[0][1] == -2.5f && decoded->position[1][1] == 1.0f;
    modelio_stl_free(decoded);
    return ok &&
        decode_error(valid, sizeof(valid) - 1, MODELIO_STL_AUTO, 0, MODELIO_STL_LIMIT) &&
        decode_error(valid, 65, MODELIO_STL_ASCII, 1, MODELIO_STL_MALFORMED) &&
        decode_error(bad_number, sizeof(bad_number) - 1, MODELIO_STL_ASCII, 1, MODELIO_STL_MALFORMED) &&
        decode_error(bad_extra, sizeof(bad_extra) - 1, MODELIO_STL_ASCII, 1, MODELIO_STL_MALFORMED) &&
        decode_error(bad_exponent, sizeof(bad_exponent) - 1, MODELIO_STL_ASCII, 1, MODELIO_STL_MALFORMED) &&
        decode_error(too_large, sizeof(too_large) - 1, MODELIO_STL_ASCII, 1, MODELIO_STL_MALFORMED);
}


/* EN: Verify binary decoding against independent byte positions, including a
 * misleading solid header and deliberate malformed/unsupported attributes.
 * RU: Проверить binary по независимым байтам, включая заголовок solid
 * и намеренно ошибочные/неподдерживаемые атрибуты.
 */
static int binary_cases(void)
{
    unsigned char data[135] = {0};
    modelio_stl_triangle *decoded = NULL;
    size_t count = 0;
    int ok;
    memcpy(data, "solid source", sizeof("solid source") - 1);
    data[80] = 1;
    data[94] = 128;
    data[95] = 63;
    data[98] = 0;
    data[99] = 64;
    ok = modelio_stl_decode(data, 134, MODELIO_STL_AUTO, 1, &decoded, &count) ==
        MODELIO_STL_OK && count == 1 && decoded->normal[2] == 1.0f &&
        decoded->position[0][0] == 2.0f;
    modelio_stl_free(decoded);
    ok = ok && decode_error(data, 133, MODELIO_STL_BINARY, 1, MODELIO_STL_MALFORMED) &&
        decode_error(data, 135, MODELIO_STL_BINARY, 1, MODELIO_STL_MALFORMED) &&
        decode_error(data, 134, MODELIO_STL_AUTO, 0, MODELIO_STL_LIMIT);
    data[132] = 1;
    ok = ok && decode_error(data, 134, MODELIO_STL_AUTO, 1, MODELIO_STL_UNSUPPORTED);
    data[132] = 0;
    data[94] = 192;
    data[95] = 127;
    ok = ok && decode_error(data, 134, MODELIO_STL_BINARY, 1, MODELIO_STL_MALFORMED);
    memset(data + 80, 255, 4);
    return ok && decode_error(data, 134, MODELIO_STL_BINARY, 1, MODELIO_STL_MALFORMED);
}


/* EN: Verify empty-model contracts, write budget and nonfinite errors.
 * RU: Проверить пустую модель, лимит записи и ошибки неконечных чисел.
 */
static int encode_cases(modelio_stl_format format)
{
    void *buffer = NULL;
    modelio_stl_triangle *decoded = NULL;
    modelio_stl_triangle triangle = {{0}, {{0}}};
    size_t size = 0;
    size_t count = 1;
    int ok;
    if (modelio_stl_encode(NULL, 0, format, 128, &buffer, &size) != MODELIO_STL_OK) {
        return 0;
    }
    ok = modelio_stl_decode(buffer, size, format, 0, &decoded, &count) ==
        MODELIO_STL_OK && decoded == NULL && count == 0;
    modelio_stl_free(decoded);
    modelio_stl_free(buffer);
    ok = ok && encode_error(&triangle, 1, format, 1, MODELIO_STL_LIMIT);
    triangle.position[0][0] = (float)INFINITY;
    return ok && encode_error(&triangle, 1, format, 2048, MODELIO_STL_MALFORMED);
}


/* EN: Run the native regression checks; print errors and return nonzero on failure.
 * RU: Запустить нативные проверки; вывести ошибку и вернуть ненулевой код при сбое.
 */
int main(void)
{
    if (!roundtrip(MODELIO_STL_ASCII) || !roundtrip(MODELIO_STL_BINARY)) {
        fprintf(stderr, "STL roundtrip failed\n");
        return 1;
    }
    if (!ascii_cases() || !binary_cases()) {
        fprintf(stderr, "STL decoder cases failed\n");
        return 2;
    }
    if (!encode_cases(MODELIO_STL_ASCII) || !encode_cases(MODELIO_STL_BINARY) ||
        !encode_error(NULL, 0, MODELIO_STL_AUTO, 2048, MODELIO_STL_ARGUMENT)) {
        fprintf(stderr, "STL encoder cases failed\n");
        return 3;
    }
    puts("PASS modelio STL ASCII/binary roundtrip and error contracts");
    return 0;
}

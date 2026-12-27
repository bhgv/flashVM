/* Copyright (c) 2026 bhgv
 * EN: Validate and exchange little-endian IEEE binary32 STL records.
 * RU: Проверка и обмен записями STL little-endian с IEEE binary32.
 */
#include "stl_internal.h"
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>


/* EN: Read four borrowed little-endian bytes as a host integer.
 * RU: Прочитать четыре заимствованных байта little-endian как целое хоста.
 */
static uint32_t read_u32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}


/* EN: Store value as four little-endian bytes at writable p.
 * RU: Записать value четырьмя байтами little-endian по адресу p.
 */
static void write_u32(unsigned char *p, uint32_t value)
{
    p[0] = (unsigned char)value;
    p[1] = (unsigned char)(value >> 8);
    p[2] = (unsigned char)(value >> 16);
    p[3] = (unsigned char)(value >> 24);
}


/* EN: Check the float layout used by binary STL; return nonzero if supported.
 * RU: Проверить представление float для binary STL; ненулевой ответ при поддержке.
 */
static int binary32_supported(void)
{
    const float one = 1.0f;
    uint32_t bits = 0;
    if (sizeof(float) != MODELIO_STL_FLOAT_BYTES || FLT_RADIX != 2 ||
        FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128) {
        return 0;
    }
    memcpy(&bits, &one, sizeof(bits));
    return bits == UINT32_C(0x3f800000);
}


/* EN: Decode four bytes p into *value; return zero on NaN or infinity.
 * RU: Декодировать четыре байта p в *value; ноль для NaN или бесконечности.
 */
static int read_float(const unsigned char *p, float *value)
{
    uint32_t bits = read_u32(p);
    if ((bits & UINT32_C(0x7f800000)) == UINT32_C(0x7f800000)) {
        return 0;
    }
    memcpy(value, &bits, sizeof(bits));
    return 1;
}


/* EN: Encode finite value into four writable bytes; return zero on nonfinite input.
 * RU: Записать конечное value в четыре байта; ноль для неконечного числа.
 */
static int write_float(unsigned char *p, float value)
{
    uint32_t bits;
    if (!isfinite(value)) {
        return 0;
    }
    memcpy(&bits, &value, sizeof(bits));
    write_u32(p, bits);
    return 1;
}


/* EN: Check whether data and size match the binary STL record-count field.
 * RU: Проверить соответствие data и size полю количества граней binary STL.
 */
int modelio_stl_binary_shape(const unsigned char *data, size_t size)
{
    size_t payload;
    if (size < MODELIO_STL_PREFIX_BYTES) {
        return 0;
    }
    payload = size - MODELIO_STL_PREFIX_BYTES;
    return payload % MODELIO_STL_FACET_BYTES == 0 &&
        (uintmax_t)(payload / MODELIO_STL_FACET_BYTES) ==
        (uintmax_t)read_u32(data + MODELIO_STL_HEADER_BYTES);
}


/* EN: Decode one record into triangle, rejecting nonfinite data and nonzero
 * vendor attribute words (not part of the supported portable geometry profile).
 * RU: Декодировать грань, отклоняя неконечные числа и нестандартный ненулевой
 * атрибут (не входит в поддерживаемый переносимый профиль).
 */
static modelio_stl_status decode_facet(const unsigned char *record,
    modelio_stl_triangle *triangle)
{
    unsigned v;
    unsigned axis;
    if (record[MODELIO_STL_ATTRIBUTE_OFFSET] != 0 ||
        record[MODELIO_STL_ATTRIBUTE_OFFSET + 1] != 0) {
        return MODELIO_STL_UNSUPPORTED;
    }
    for (axis = 0; axis < 3; ++axis) {
        if (!read_float(record, &triangle->normal[axis])) {
            return MODELIO_STL_MALFORMED;
        }
        record += MODELIO_STL_FLOAT_BYTES;
    }
    for (v = 0; v < 3; ++v) {
        for (axis = 0; axis < 3; ++axis) {
            if (!read_float(record, &triangle->position[v][axis])) {
                return MODELIO_STL_MALFORMED;
            }
            record += MODELIO_STL_FLOAT_BYTES;
        }
    }
    return MODELIO_STL_OK;
}


/* EN: Decode an exact binary span, allocating at most limit triangles.
 * Return owned array and count only on success; empty input model yields NULL.
 * RU: Прочитать точный диапазон binary с лимитом limit граней.
 * Только при успехе вернуть массив и число; пустая модель даёт NULL.
 */
modelio_stl_status modelio_stl_binary_decode(const unsigned char *data,
    size_t size, size_t limit, modelio_stl_triangle **out, size_t *count)
{
    size_t n;
    size_t i;
    modelio_stl_triangle *result = NULL;
    if (!binary32_supported()) {
        return MODELIO_STL_UNSUPPORTED;
    }
    if (!modelio_stl_binary_shape(data, size)) {
        return MODELIO_STL_MALFORMED;
    }
    n = (size - MODELIO_STL_PREFIX_BYTES) / MODELIO_STL_FACET_BYTES;
    if (n > limit || n > SIZE_MAX / sizeof(*result)) {
        return MODELIO_STL_LIMIT;
    }
    if (n != 0) {
        result = (modelio_stl_triangle *)malloc(n * sizeof(*result));
        if (result == NULL) {
            return MODELIO_STL_MEMORY;
        }
    }
    for (i = 0; i < n; ++i) {
        modelio_stl_status status = decode_facet(data + MODELIO_STL_PREFIX_BYTES +
            i * MODELIO_STL_FACET_BYTES, &result[i]);
        if (status != MODELIO_STL_OK) {
            free(result);
            return status;
        }
    }
    *out = result;
    *count = n;
    return MODELIO_STL_OK;
}


/* EN: Write a facet to record, returning an error for nonfinite coordinates.
 * RU: Записать грань в record; ошибка при неконечных координатах.
 */
static modelio_stl_status encode_facet(unsigned char *record,
    const modelio_stl_triangle *triangle)
{
    unsigned v;
    unsigned axis;
    for (axis = 0; axis < 3; ++axis) {
        if (!write_float(record, triangle->normal[axis])) {
            return MODELIO_STL_MALFORMED;
        }
        record += MODELIO_STL_FLOAT_BYTES;
    }
    for (v = 0; v < 3; ++v) {
        for (axis = 0; axis < 3; ++axis) {
            if (!write_float(record, triangle->position[v][axis])) {
                return MODELIO_STL_MALFORMED;
            }
            record += MODELIO_STL_FLOAT_BYTES;
        }
    }
    record[0] = 0;
    record[1] = 0;
    return MODELIO_STL_OK;
}


/* EN: Encode borrowed triangles to a new binary span of at most limit bytes;
 * only successful operations change *out and *size.
 * RU: Закодировать заимствованные грани в новый буфер до limit байт;
 * *out и *size меняются лишь при успехе.
 */
modelio_stl_status modelio_stl_binary_encode(const modelio_stl_triangle *triangles,
    size_t count, size_t limit, void **out, size_t *size)
{
    size_t bytes;
    size_t i;
    unsigned char *result;
    if (!binary32_supported()) {
        return MODELIO_STL_UNSUPPORTED;
    }
    if ((uintmax_t)count > UINT32_MAX ||
        count > (SIZE_MAX - MODELIO_STL_PREFIX_BYTES) / MODELIO_STL_FACET_BYTES) {
        return MODELIO_STL_LIMIT;
    }
    bytes = MODELIO_STL_PREFIX_BYTES + count * MODELIO_STL_FACET_BYTES;
    if (bytes > limit) {
        return MODELIO_STL_LIMIT;
    }
    result = (unsigned char *)malloc(bytes);
    if (result == NULL) {
        return MODELIO_STL_MEMORY;
    }
    memset(result, 0, MODELIO_STL_HEADER_BYTES);
    memcpy(result, "modelio STL", sizeof("modelio STL") - 1);
    write_u32(result + MODELIO_STL_HEADER_BYTES, (uint32_t)count);
    for (i = 0; i < count; ++i) {
        modelio_stl_status status = encode_facet(result + MODELIO_STL_PREFIX_BYTES +
            i * MODELIO_STL_FACET_BYTES, &triangles[i]);
        if (status != MODELIO_STL_OK) {
            free(result);
            return status;
        }
    }
    *out = result;
    *size = bytes;
    return MODELIO_STL_OK;
}

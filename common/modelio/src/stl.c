/* Copyright (c) 2026 bhgv
 * EN: Validate public codec calls, select the representation and release outputs.
 * RU: Проверка публичных вызовов, выбор представления и освобождение результатов.
 */
#include "stl_internal.h"
#include <stdlib.h>


/* EN: Decode the borrowed byte span, bounded by max_triangles. On success
 * transfer the allocated array and count, otherwise leave outputs unchanged.
 * RU: Декодировать заимствованный диапазон с лимитом max_triangles.
 * Передать массив и число при успехе, иначе не менять результаты.
 */
modelio_stl_status modelio_stl_decode(const void *data, size_t size,
    modelio_stl_format format, size_t max_triangles,
    modelio_stl_triangle **out, size_t *out_count)
{
    const unsigned char *bytes = (const unsigned char *)data;
    if (data == NULL || out == NULL || out_count == NULL) {
        return MODELIO_STL_ARGUMENT;
    }
    if (format == MODELIO_STL_AUTO) {
        if (modelio_stl_binary_shape(bytes, size)) {
            format = MODELIO_STL_BINARY;
        } else {
            format = MODELIO_STL_ASCII;
        }
    }
    if (format == MODELIO_STL_BINARY) {
        return modelio_stl_binary_decode(bytes, size, max_triangles, out, out_count);
    }
    if (format == MODELIO_STL_ASCII) {
        return modelio_stl_ascii_decode(bytes, size, max_triangles, out, out_count);
    }
    return MODELIO_STL_ARGUMENT;
}


/* EN: Encode count borrowed triangles within max_bytes, transferring buffer
 * ownership and length only on success. AUTO is invalid for writing.
 * RU: Закодировать count заимствованных граней с лимитом max_bytes, передав
 * буфер и длину только при успехе. AUTO не подходит для записи.
 */
modelio_stl_status modelio_stl_encode(const modelio_stl_triangle *triangles,
    size_t count, modelio_stl_format format, size_t max_bytes,
    void **out, size_t *out_size)
{
    if ((triangles == NULL && count != 0) || out == NULL || out_size == NULL) {
        return MODELIO_STL_ARGUMENT;
    }
    if (count > SIZE_MAX / sizeof(*triangles)) {
        return MODELIO_STL_LIMIT;
    }
    if (format == MODELIO_STL_BINARY) {
        return modelio_stl_binary_encode(triangles, count, max_bytes, out, out_size);
    }
    if (format == MODELIO_STL_ASCII) {
        return modelio_stl_ascii_encode(triangles, count, max_bytes, out, out_size);
    }
    return MODELIO_STL_ARGUMENT;
}


/* EN: Release a decoder/encoder result or NULL; no graphics resources are owned.
 * RU: Освободить результат чтения/записи или NULL; графических ресурсов нет.
 */
void modelio_stl_free(void *buffer)
{
    free(buffer);
}

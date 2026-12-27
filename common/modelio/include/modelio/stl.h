/* Copyright (c) 2026 bhgv
 * EN: Portable memory-based STL triangle exchange, independent of graphics and filesystems.
 * RU: Переносимый обмен треугольниками STL в памяти, независимо от графики и файловых систем.
 */
#ifndef MODELIO_STL_H
#define MODELIO_STL_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Explicit STL representation or automatic detection for decoding.
 * RU: Явное представление STL или автоматическое определение при чтении.
 */
typedef enum modelio_stl_format {
    MODELIO_STL_AUTO = 0,    /* Detect exact binary length first / сначала точная длина binary. */
    MODELIO_STL_ASCII = 1,   /* Text grammar / текстовая грамматика. */
    MODELIO_STL_BINARY = 2   /* Little-endian triangle records / записи little-endian. */
} modelio_stl_format;


/* EN: Errors returned without replacing caller output values.
 * RU: Ошибки, при которых выходные значения вызывающего кода не меняются.
 */
typedef enum modelio_stl_status {
    MODELIO_STL_OK = 0,          /* Success / успех. */
    MODELIO_STL_ARGUMENT,        /* Invalid API arguments / неверные аргументы API. */
    MODELIO_STL_MALFORMED,       /* Invalid syntax or length / неверный синтаксис или размер. */
    MODELIO_STL_LIMIT,           /* Configured or representational limit / лимит. */
    MODELIO_STL_MEMORY,          /* Allocation failure / отказ выделения памяти. */
    MODELIO_STL_UNSUPPORTED      /* Unsupported representation / неподдерживаемое представление. */
} modelio_stl_status;


/* EN: A triangle in original model coordinates, without implicit rescaling or normalization.
 * RU: Треугольник в исходных координатах модели, без масштабирования или нормализации.
 */
typedef struct modelio_stl_triangle {
    float normal[3];       /* Facet normal as stored / нормаль грани из файла. */
    float position[3][3];  /* Three ordered xyz positions / три упорядоченные позиции xyz. */
} modelio_stl_triangle;


/* EN: Decode size bytes at data as format, accepting at most max_triangles.
 * On success transfer a newly allocated triangle array to *out (NULL for an empty
 * model) and its count to *out_count. On error both outputs stay unchanged.
 * Inputs are borrowed and must remain stable during the synchronous call.
 * RU: Декодировать size байт data в формате format, не более max_triangles.
 * При успехе передать новый массив в *out (NULL для пустой модели) и число
 * треугольников в *out_count. При ошибке оба результата неизменны.
 * Вход заимствован и должен оставаться неизменным во время синхронного вызова.
 */
modelio_stl_status modelio_stl_decode(const void *data, size_t size,
    modelio_stl_format format, size_t max_triangles,
    modelio_stl_triangle **out, size_t *out_count);


/* EN: Encode count borrowed triangles in the explicit ASCII or binary format.
 * At most max_bytes output bytes are permitted. On success *out owns a new
 * byte buffer of *out_size bytes; it is not NUL terminated. On error both
 * outputs stay unchanged. Inputs must remain stable throughout the call.
 * RU: Закодировать count заимствованных треугольников в явный ASCII или binary.
 * Не более max_bytes байт результата. При успехе *out владеет новым буфером
 * длины *out_size, без завершающего NUL. При ошибке результаты неизменны.
 * Вход должен оставаться неизменным в течение вызова.
 */
modelio_stl_status modelio_stl_encode(const modelio_stl_triangle *triangles,
    size_t count, modelio_stl_format format, size_t max_bytes,
    void **out, size_t *out_size);


/* EN: Release a buffer returned by this library (NULL is allowed).
 * RU: Освободить буфер, возвращённый этой библиотекой (NULL допустим).
 */
void modelio_stl_free(void *buffer);

#ifdef __cplusplus
}
#endif
#endif

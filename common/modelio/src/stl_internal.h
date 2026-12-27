/* Copyright (c) 2026 bhgv
 * EN: Internal STL codec contracts and wire representation constants.
 * RU: Внутренние контракты кодеков STL и константы формата файла.
 */
#ifndef MODELIO_STL_INTERNAL_H
#define MODELIO_STL_INTERNAL_H
#include "modelio/stl.h"
#include <stdint.h>

#define MODELIO_STL_HEADER_BYTES 80u       /* Opaque binary header / заголовок binary. */
#define MODELIO_STL_PREFIX_BYTES 84u       /* Header and uint32 count / заголовок и число граней. */
#define MODELIO_STL_FACET_BYTES 50u        /* Floats and uint16 attribute / грань и атрибут. */
#define MODELIO_STL_ATTRIBUTE_OFFSET 48u   /* Attribute field in facet / смещение атрибута. */
#define MODELIO_STL_FLOAT_BYTES 4u         /* IEEE 754 binary32 / формат binary32. */

/* EN: Internal functions use the public decode/encode ownership and limit contracts.
 * RU: Внутренние функции используют контракты публичных операций и лимиты.
 */
modelio_stl_status modelio_stl_binary_decode(const unsigned char *data,
    size_t size, size_t limit, modelio_stl_triangle **out, size_t *count);
modelio_stl_status modelio_stl_binary_encode(const modelio_stl_triangle *triangles,
    size_t count, size_t limit, void **out, size_t *size);
modelio_stl_status modelio_stl_ascii_decode(const unsigned char *data,
    size_t size, size_t limit, modelio_stl_triangle **out, size_t *count);
modelio_stl_status modelio_stl_ascii_encode(const modelio_stl_triangle *triangles,
    size_t count, size_t limit, void **out, size_t *size);


/* EN: Return nonzero if the size exactly matches the binary record count.
 * RU: Ненулевой результат, если размер точно соответствует числу записей binary.
 */
int modelio_stl_binary_shape(const unsigned char *data, size_t size);
#endif

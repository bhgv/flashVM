/* Copyright (c) 2027 bhgv
 * EN: Locate one embedded glTF buffer without opening a resource.
 * RU: Найти единственный встроенный буфер glTF без открытия ресурса.
 */
#ifndef MODELIO_GLTF_EMBEDDED_H
#define MODELIO_GLTF_EMBEDDED_H
#include "glb.h"

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Offsets into the unchanged UTF-8 input, in bytes.
 * RU: Смещения в неизменном входном тексте UTF-8 в байтах. */
typedef struct modelio_gltf_embedded_info {
    size_t first;       /* EN/RU: Start of removable member / начало удаляемого поля. */
    size_t after;       /* EN/RU: First retained suffix byte / начало сохраняемого хвоста. */
    size_t offset;      /* EN/RU: First Base64 byte / начало Base64. */
    size_t length;      /* EN/RU: Encoded byte count / размер Base64. */
    size_t byte_length; /* EN/RU: Declared decoded size / заявленный размер данных. */
} modelio_gltf_embedded_info;


/* EN: Inspect size bytes of stable JSON. On success remove [first,after)
 * to form GLB JSON and decode length bytes at offset separately. Caller
 * verifies Base64 and decoded size. On failure leave out untouched.
 * No I/O, allocation, callbacks or retained pointers.
 * RU: Проверить size байт неизменного JSON. При успехе убрать [first,after)
 * для JSON чанка GLB и отдельно декодировать length байт с offset.
 * Вызывающий проверяет Base64 и размер результата. При отказе out неизменен.
 * Без ввода-вывода, выделений, обратных вызовов и сохранения указателей. */
modelio_glb_status modelio_gltf_embedded_buffer(const void *json, size_t size, modelio_gltf_embedded_info *out);

#ifdef __cplusplus
}
#endif
#endif

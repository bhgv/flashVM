/* Copyright (c) 2026 bhgv
 * EN: Reference sample storage, resolve, and deterministic sample offsets.
 * RU: Хранилище проб, resolve и детерминированные смещения проб эталона.
 */
#ifndef FLASHVM_GRAPHICS_MULTISAMPLE_PRIVATE_H
#define FLASHVM_GRAPHICS_MULTISAMPLE_PRIVATE_H

#include "graphics_device_internal.h"


#define FVM_REFERENCE_RGBA_BYTES 4U /* Packed RGBA8 sample / Размер RGBA8. */


/* EN: Set all retained back samples after provider clear succeeds. No failure.
 * RU: Задать все пробы back после успеха clear провайдера. Без отказа. */
void fvm_graphics_multisample_clear(FVM_GraphicsDevice *device, FVM_RasterColor color);


/* EN: Average each independent channel of pixel-major, packed samples.
 * Prevalidated count 2/4, destination exactly pixel_count RGBA8 pixels.
 * Buffers are distinct and borrowed; no allocation or failure.
 * RU: Усреднить каждый независимый канал плотных проб пикселя. Проверенное
 * число 2/4, выход pixel_count пикселей RGBA8. Буферы раздельны и
 * заимствованы; без выделения памяти и ошибок. */
void fvm_graphics_multisample_resolve(const unsigned char *samples,
    unsigned char *resolved, size_t pixel_count, unsigned int sample_count);


/* EN: Return fixed offset in a pixel, for valid count and index.
 * RU: Вернуть фиксированное смещение в пикселе для допустимого числа и индекса. */
void fvm_graphics_multisample_offset(unsigned int count, unsigned int index,
    double *x, double *y);

#endif

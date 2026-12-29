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
 * Prevalidated count 2/4/8, destination exactly pixel_count RGBA8 pixels.
 * Buffers are distinct and borrowed; no allocation or failure.
 * RU: Усреднить каждый независимый канал плотных проб пикселя. Проверенное
 * число 2/4/8, выход pixel_count пикселей RGBA8. Буферы раздельны и
 * заимствованы; без выделения памяти и ошибок. */
void fvm_graphics_multisample_resolve(const unsigned char *samples,
    unsigned char *resolved, size_t pixel_count, unsigned int sample_count);


/* EN: Validate a reference count independently of provider admission.
 * RU: Проверить число проб независимо от допуска провайдера. */
int fvm_graphics_multisample_valid(unsigned int samples);


/* EN: Expand resolved 4 or 8 byte texels from the prefix of a sample-sized buffer
 * into all of its pixel-major samples, in reverse order. No allocation.
 * RU: Развернуть тексели по 4 или 8 байт из начала буфера проб во все пробы по пикселям,
 * в обратном порядке. Без выделения памяти. */
void fvm_graphics_multisample_expand(unsigned char *pixels,
    size_t pixel_count, unsigned int samples, size_t stride);


/* EN: Average finite RGBA16F samples into a separate private image.
 * Count is 2/4/8 per pixel. Identical channel words survive exactly.
 * The caller discards the whole image if a nonfinite sample is found.
 * RU: Усреднить конечные RGBA16F в отдельную рабочую картинку.
 * На пиксель 2/4/8 проб. Совпадающие слова канала остаются без изменений.
 * При неконечной пробе вызывающий отбрасывает всю рабочую картинку. */
FVM_Result fvm_graphics_multisample_resolve_half(const unsigned char *samples,
    unsigned char *resolved, size_t pixels, unsigned int count);


/* EN: Return fixed offset in a pixel, for valid count and index.
 * RU: Вернуть фиксированное смещение в пикселе для допустимого числа и индекса. */
void fvm_graphics_multisample_offset(unsigned int count, unsigned int index,
    double *x, double *y);

#endif

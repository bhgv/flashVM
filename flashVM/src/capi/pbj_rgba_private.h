/* Copyright (c) 2026 bhgv
 * EN: Shared checked pixel-span admission for native PBJ raster adapters.
 * RU: Общий проверенный допуск диапазона пикселей для растровых адаптеров PBJ.
 */
#ifndef FVM_PBJ_RGBA_PRIVATE_H
#define FVM_PBJ_RGBA_PRIVATE_H

#include <stddef.h>

/* EN: Return nonzero when a positive RGBA8 image fits the supplied capacity.
 * width/height are pixels, stride and capacity are bytes. Last-row padding
 * is not required. No memory access.
 * RU: Ненулевой результат, когда положительный растр RGBA8 помещается.
 * width/height — пиксели, stride и capacity — байты. Заполнение последней
 * строки не обязательно. Без чтения памяти.
 */
int pbj_rgba_span(size_t width, size_t height, size_t stride, size_t capacity);

#endif

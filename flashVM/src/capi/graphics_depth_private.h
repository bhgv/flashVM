/* Copyright (c) 2026 bhgv
 * EN: Private D24S8 wire arithmetic shared by allocation, clear and raster.
 * RU: Закрытая арифметика D24S8 для выделения, очистки и растера.
 */
#ifndef FLASHVM_GRAPHICS_DEPTH_PRIVATE_H
#define FLASHVM_GRAPHICS_DEPTH_PRIVATE_H
#include "flashvm/graphics_depth.h"

#define FVM_DRAW_DEPTH_MAX 16777215UL /* D24 unorm max / Максимум D24. */
#define FVM_DRAW_DEPTH_STRIDE 4U /* Three depth bytes and stencil / 3+1 байт. */

/* EN: Quantize normalized depth with nearest rounding; clamp finite inputs.
 * RU: Округлить нормализованную глубину к ближайшей, ограничить конечные входы. */
unsigned long fvm_draw_depth_value(double depth);

/* EN: Load/store only D24; stencil byte remains untouched.
 * RU: Читать/писать только D24; байт stencil сохраняется. */
unsigned long fvm_draw_depth_read(const unsigned char *pixel);
void fvm_draw_depth_write(unsigned char *pixel, unsigned long value);

/* EN: Compare incoming and stored quantized depth using a closed selector.
 * RU: Сравнить новую и сохранённую глубину по закрытому селектору. */
int fvm_draw_depth_compare(FVM_GraphicsCompare compare, unsigned long incoming, unsigned long stored);
#endif

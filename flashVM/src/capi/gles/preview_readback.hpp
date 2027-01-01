/* Copyright (c) 2027 bhgv
 * EN: Complete top-down preview images from a bounded GPU color read.
 * RU: Полные изображения просмотра сверху вниз из ограниченного чтения GPU.
 */
#ifndef FVM_GLES_PREVIEW_READBACK_HPP
#define FVM_GLES_PREVIEW_READBACK_HPP
#include "preview.hpp"


/* EN: Fill caller-owned width*height RGBA8 pixels with transparent or opaque
 * black. The buffer must hold all checked pixels.
 * RU: Заполнить width*height пикселей RGBA8 вызывающего прозрачным или
 * непрозрачным чёрным; размер буфера должен быть проверен. */
void fvm_gles_preview_background(unsigned int width, unsigned int height, bool transparent,
    unsigned char *pixels);


/* EN: On the current private GL context read region into caller-owned
 * width*height top-down RGBA8, filling only its complement. Return false on
 * GL error; scratch must not be published then. Reverse packing is optional;
 * cpu_flip_rows reports the number of row pairs swapped on success.
 * RU: В текущем частном GL-контексте прочитать region в RGBA8 width*height
 * вызывающего сверху вниз, заполнить только дополнение. При false рабочая
 * копия не публикуется. Обратная упаковка необязательна; cpu_flip_rows —
 * число пар строк, переставленных CPU при успехе. */
bool fvm_gles_preview_readback(const FvmGl *gl, unsigned int width, unsigned int height,
    bool transparent, const FvmPreviewRect &region, unsigned char *pixels, size_t &cpu_flip_rows);
#endif

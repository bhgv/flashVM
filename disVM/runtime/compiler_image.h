/* Copyright (c) 2026 bhgv
 * EN: Internal image inspection for the paired desktop.
 * RU: Внутренняя проверка растра для парной IDE.
 */
#ifndef DVM_COMPILER_IMAGE_H
#define DVM_COMPILER_IMAGE_H
#include "compiler_engine.h"

#define DVM_SCENE_IMAGE 4 /* Checked image dimensions / проверенные размеры изображения. */

/* EN: Decode copied source bytes and return owned ASCII format|width|height or a diagnostic.
 * RU: Декодировать копию исходника и вернуть собственный ASCII тип|ширина|высота либо ошибку. */
void dvm_scene_image(const unsigned char *source, size_t size, DvmCompileOutput *output);

#endif

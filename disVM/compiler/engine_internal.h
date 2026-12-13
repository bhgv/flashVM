/* Copyright (c) 2026 bhgv
 * EN: Reuse the compiler's bounded stage capture without taking stream ownership.
 * RU: Использовать ограниченное копирование результата без владения потоком.
 */
#ifndef DVM_COMPILER_ENGINE_INTERNAL_H
#define DVM_COMPILER_ENGINE_INTERNAL_H
#include "compiler_engine.h"
#include <stdio.h>


/* EN: Copy one complete staged stream to owned bytes. The caller retains stream.
 * RU: Скопировать готовый временный поток в собственный массив. Поток заимствован. */
DvmCompileStage dvm_compiler_capture(FILE *stream, unsigned char **destination, size_t *size);

#endif

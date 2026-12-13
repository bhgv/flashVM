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


/* EN: Compile a single borrowed AS3 source to SWF 9 with optional ABC positions.
 * The legacy single-source result carries no separate editor source index.
 * RU: Скомпилировать заимствованный исходник AS3 в SWF 9 с необязательными
 * позициями ABC. Результат одного файла выдаётся без отдельного индекса исходников. */
void dvm_compile_as3_single(const unsigned char *source, size_t size, int optimize,
    int debug, DvmCompileOutput *output);

#endif

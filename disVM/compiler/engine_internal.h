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


/* EN: Validate unsigned exact version and encoding before callbacks.
 * RU: Проверить точную версию и формат до вызовов поставщика. */
int dvm_as3_target_valid(unsigned version, DvmAs3Encoding encoding);

/* EN: Return shared AUTO level for exact version, or zero when absent.
 * RU: Вернуть общий уровень AUTO версии либо ноль при отсутствии. */
unsigned dvm_as3_target_profile(unsigned version);

#endif

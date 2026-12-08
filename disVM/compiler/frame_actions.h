/* Copyright (c) 2026 bhgv
 * EN: Private source and bytecode boundaries for a portable AS2 frame action.
 * RU: Внутренние границы исходника и байткода переносимого действия AS2.
 */
#ifndef DVM_FRAME_ACTIONS_H
#define DVM_FRAME_ACTIONS_H
#include "compiler_engine.h"
#include <stdio.h>


/* EN: Open a seekable frame compiler stream, anonymous in memory on Linux.
 * Return NULL on failure. The caller owns the stream and closes it with fclose.
 * RU: Открыть перематываемый поток компиляции кадра, анонимный в памяти на Linux.
 * При отказе вернуть NULL. Вызывающий владеет потоком и закрывает его через fclose. */
FILE *dvm_frame_staging(void);


/* EN: Lower borrowed UTF-8 bytes to FIR in stream, using the optional View frontend.
 * RU: Преобразовать заимствованные байты UTF-8 в FIR через подключённый View. */
int dvm_frame_source(FILE *stream, const unsigned char *source, size_t size, DvmCompileOutput *output, int debug);


/* EN: Validate a single borrowed SWO and publish an owned standard AVM1 byte block.
 * RU: Проверить один SWO и выдать собственный блок стандартного байткода AVM1. */
void dvm_frame_actions(const unsigned char *swo, size_t size, DvmCompileOutput *output);

#endif

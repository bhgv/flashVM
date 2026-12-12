/* Copyright (c) 2026 bhgv
 * EN: Public ABC backend for verified scalar FIR.
 * RU: Публичный backend ABC для проверенного скалярного FIR.
 */
#ifndef FIR_ABC_H
#define FIR_ABC_H
#include "fir.h"

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Verify module and emit an ABC 46.16 scalar script to caller-owned output.
 * Compilation failures write nothing. An I/O failure may leave partial output.
 * RU: Проверить module и записать скалярный скрипт ABC 46.16 в output.
 * Ошибки компиляции не пишут данные. При ошибке вывода возможна неполная запись. */
int fir_abc(FILE *output, FirModule *module, char *error, size_t capacity);

/* EN: Emit the source filename and statement lines from marked FIR into ABC.
 * RU: Записать в ABC имя исходника и строки операторов из размеченного FIR. */
int fir_abc_debug(FILE *output, FirModule *module, const char *source, char *error, size_t capacity);

#ifdef __cplusplus
}
#endif
#endif

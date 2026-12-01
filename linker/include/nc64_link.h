/* Copyright (c) 2026 bhgv
 * EN: Link FIR machine instructions and symbolic relocations into one NC64 image.
 * RU: Линковка машинных инструкций FIR и релокаций в один образ NC64. */
#ifndef SWL_NC64_LINK_H
#define SWL_NC64_LINK_H
#include "swl.h"


struct FirNc64Module;


/* EN: Read a FIR unit, compute its final instruction PCs, resolve references, then call writer
 * once with a complete image. The writer and error buffer are borrowed. On link failure the
 * writer is never called. Return 1 on success or 0 and an optional bounded diagnostic.
 * RU: Прочитать FIR, вычислить итоговые PC, разрешить ссылки и передать полный образ writer.
 * При ошибке линковки writer не вызывается. Результат 1 при успехе либо 0 с диагностикой. */
int swl_link_nc64(const struct FirNc64Module *module, SwlWriter writer, void *context,
    char *error, size_t capacity);
#endif

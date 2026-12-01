/* Copyright (c) 2026 bhgv
 * EN: Checked compiler input shared by the root and include file paths.
 * RU: Проверенный ввод компилятора для основного файла и include. */
#ifndef LIMBO_COCOR_INPUT_H
#define LIMBO_COCOR_INPUT_H
#include "tokens.h"


/* EN: Consume the opened input and return an owned, checked snapshot or nil.
 * RU: Принять открытый вход и вернуть проверенную копию или nil. */
Biobuf *limbo_cocor_input(Biobuf *original, const char *path);


/* EN: Advance to the next scanned token, returning zero at this file's EOF.
 * RU: Взять очередной токен сканера, вернуть ноль в конце данного файла. */
int limbo_cocor_next(Biobuf *input, LimboTokenSpan *span);


/* EN: Retire a snapshot and close its descriptor.
 * RU: Освободить копию исходника и закрыть её дескриптор. */
int limbo_cocor_close(Biobuf *input);


/* EN: Release any source frames still owned after a parser exit.
 * RU: Закрыть оставшиеся исходники после завершения разбора. */
void limbo_cocor_finish(void);
#endif

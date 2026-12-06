/* Copyright (c) 2026 bhgv
 * EN: Shared grammar-table and source emission for the ActionScript profiles.
 * RU: Общий вывод таблиц грамматики и исходника профилей ActionScript.
 */
#ifndef COCOR_AS_EMIT_H
#define COCOR_AS_EMIT_H
#include <stdio.h>
#include "crt.h"


/* EN: Borrow one validated grammar and an output stream through emission.
 * RU: Заимствовать проверенную грамматику и выходной поток на время генерации. */
typedef struct
{
    FILE *out;       /* Output stream, owned by the driver. */
    const char *name; /* Validated COMPILER name, also the emitted symbol prefix. */
    int dialect;     /* ActionScript 1, 2 or 3. */
    int rule;        /* Current nonterminal for Coco/R follower sets. */
    int depth;       /* Indentation relative to the generated compilation unit. */
} AsEmitter;


/* EN: Print one line prefix and formatted body to out. Format follows printf.
 * RU: Записать отступ и тело строки в out. Формат как у printf. */
void as_line(AsEmitter *emitter, const char *format, ...);


/* EN: Emit a byte string as an ActionScript string literal, escaping syntax.
 * RU: Записать строку байтов как литерал ActionScript с экранированием. */
void as_string(FILE *out, const char *bytes);


/* EN: Write scanner table initialization into the parser's local body.
 * RU: Записать инициализацию таблиц сканера в локальное тело парсера. */
void as_tables(AsEmitter *emitter);


/* EN: Emit one standalone parser. Returns nonzero on stream failure.
 * RU: Вывести автономный парсер. Ненулевое значение означает ошибку потока. */
int as_emit(FILE *out, const char *name, int dialect);
#endif

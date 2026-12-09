/* Copyright (c) 2026 bhgv
 * EN: Opt-in statement markers for AVM1 source debugging.
 * RU: Служебные метки операторов для отладки AVM1.
 */
#ifndef FIR_SOURCE_MARKED_H
#define FIR_SOURCE_MARKED_H
#include "fir.h"


/* EN: Lower borrowed ActionScript source with exact statement markers into
 * output. Return its normal compiler status and optional first diagnostic.
 * The parser remains serial and the caller owns its streams and buffers.
 * RU: Преобразовать заимствованный ActionScript с метками операторов в output.
 * Вернуть статус компиляции и первую диагностику. Парсер требует сериализации.
 * Потоки и буферы принадлежат вызывающему. */
int fir_source_marked(FILE *input, FILE *output, FirLanguage language, const char *name,
    char *error, size_t capacity, FirSourceDiagnostic *diagnostic);


/* EN: Record the next parsed statement's authored line during marked lowering.
 * RU: Записать исходную строку следующего оператора при сборке с метками. */
void fir_source_statement_line(int line);
#endif

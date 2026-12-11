/* Copyright (c) 2026 bhgv
 * EN: Lex a counted UTF-8 source slice into one palette index per scalar.
 * RU: Разобрать срез UTF-8 в индексы палитры по одному на символ.
 */
#ifndef FVM_PROGRAM_SYNTAX_H
#define FVM_PROGRAM_SYNTAX_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Advance the incoming state across size bytes. If ink is supplied,
 * its capacity must be at least size. Return the outgoing lexer state.
 * RU: Продвинуть состояние по size байтам. Если задан ink, его ёмкость
 * не меньше size. Вернуть выходное состояние лексера. */
unsigned fvm_program_lex(const char *text, size_t size, int limbo, unsigned state, char *ink);

#ifdef __cplusplus
}
#endif
#endif

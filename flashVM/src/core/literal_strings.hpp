/* Copyright (c) 2026 bhgv
 * EN: Keep an owner-local weak cache of immutable AVM1 string operands.
 * RU: Хранить слабый кэш неизменяемых строковых операндов AVM1 у владельца.
 */
#ifndef FVM_LITERAL_STRINGS_HPP
#define FVM_LITERAL_STRINGS_HPP /* Private string operand cache declarations. */

#include "flashvm/value.h"

#define FVM_LITERAL_STRING_SLOTS 256U /* Entries per execution context. */


/* [GC:] EN: Cache addresses as integers. Only the string arena owns bytes.
 * RU: Кэшировать адреса как числа. Байты принадлежат строковой куче. */
struct FVM_LiteralStrings
{
    size_t addresses[FVM_LITERAL_STRING_SLOTS]; /* Weak address per hash slot. */


    /* [GC:] EN: Initialize an empty cache. / RU: Инициализировать пустой кэш. */
    FVM_LiteralStrings() : addresses()
    {
    }
};


/* [GC:] EN: Copy counted bytes into context storage or reuse identical owned
 * bytes. Set out on success. Call on the context owner and keep the result
 * reachable through the normal operand roots before a collection.
 * RU: Скопировать length байт text в context или использовать те же байты
 * из кучи. При успехе записать out. Вызов у владельца context. Перед сборкой
 * сохранить результат среди обычных корней операндов. */
FVM_Result fvm_literal_string(FVM_Context *context, const char *text, size_t length, FVM_Value *out);

#endif

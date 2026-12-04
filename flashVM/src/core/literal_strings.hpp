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


/* [GC:] EN: Import length bytes of AVM1 operands from text and return the
 * interned result in out. Loaded SWF 1–5 widens each byte to its Unicode
 * code unit. Loaded SWF 6–8 uses the bounded Flash UTF-8 decoder. Direct
 * Push in SWF 8 retains decoded zero units; ConstantPool terminates on them.
 * Call on the context owner and retain out before collection.
 * RU: Импортировать length байт операнда AVM1 из text и вернуть строку в out.
 * В SWF 1–5 каждый байт преобразуется в одноимённую единицу Unicode.
 * В SWF 6–8 используется декодер UTF-8 Flash с контролем границ. Прямой
 * Push в SWF 8 сохраняет декодированный ноль, а ConstantPool завершает строку.
 * Вызывать у владельца context и сохранить out среди корней до сборки. */
FVM_Result fvm_literal_string(FVM_Context *context, const char *text, size_t length, FVM_Value *out,
    bool direct_push = false);

#endif

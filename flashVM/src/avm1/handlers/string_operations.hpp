/* Copyright (c) 2026 bhgv
 * EN: Shared string operations used by AVM1 opcodes and the C execution API.
 * RU: Общие строковые операции байт-кода AVM1 и интерфейса выполнения C.
 */
#ifndef FVM_AVM1_STRING_OPERATIONS_HPP
#define FVM_AVM1_STRING_OPERATIONS_HPP /* Private string operations shared by both execution modes. */
#include "flashvm/value.h"
#include "string_operation_constants.h"
#include "../../core/unicode_constants.h"


/* EN: Select the original opcode semantics or the public C helper contract.
 * RU: Выбрать семантику команды исходного плеера или контракт функции C. */
enum FVM_AVM1StringMode
{
    FVM_AVM1_STRING_API,       /* Historical public API in every context. */
    FVM_AVM1_STRING_ACTION,    /* Ordinary AVM1 action. */
    FVM_AVM1_STRING_MB_ACTION  /* Multibyte AVM1 action. */
};


/* EN: Exclusive unit bound for a byte string under the selected contract.
 * RU: Верхняя исключающая граница единицы байтовой строки для заданного контракта. */
inline unsigned int fvm_avm1_legacy_unit_limit(FVM_AVM1StringMode mode)
{
    return mode == FVM_AVM1_STRING_API ? FVM_UTF8_ASCII_LIMIT : FVM_STRING_LEGACY_BYTE_MASK + 1U;
}


/* EN: Coerce input and count units into out. The output changes only on success.
 * RU: Преобразовать input и записать число единиц в out только при успехе. */
FVM_Result fvm_avm1_string_length(FVM_Context *context, FVM_AVM1StringMode mode, const FVM_Value *input, FVM_Value *out);


/* EN: Coerce length, start and input in that order. Return the retained substring in out.
 * RU: Преобразовать length, start и input по очереди. Вернуть сохранённую подстроку в out. */
FVM_Result fvm_avm1_string_extract(FVM_Context *context,
                                   FVM_AVM1StringMode mode,
                                   const FVM_Value *input,
                                   const FVM_Value *start,
                                   const FVM_Value *length,
                                   FVM_Value *out);


/* EN: Read the first coerced unit into out, with zero for an empty string.
 * RU: Преобразовать input и вернуть в out первую единицу или ноль для пустой строки. */
FVM_Result fvm_avm1_char_code(FVM_Context *context, FVM_AVM1StringMode mode, const FVM_Value *input, FVM_Value *out);


/* EN: Coerce input and generate a retained character string under mode.
 * RU: Преобразовать input и создать сохранённую строку согласно mode. */
FVM_Result fvm_avm1_char_from_code(FVM_Context *context,
                                   FVM_AVM1StringMode mode,
                                   const FVM_Value *input,
                                   FVM_Value *out);

#endif

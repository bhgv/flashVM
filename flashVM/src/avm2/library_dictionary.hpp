/* Copyright (c) 2026 bhgv
 * [GC:] EN: Public property and enumeration operations on an owner-local AS3 Dictionary.
 * RU: Доступ к свойствам и перечисление элементов AS3 Dictionary владельца.
 */
#ifndef FVM_AVM2_LIBRARY_DICTIONARY_HPP
#define FVM_AVM2_LIBRARY_DICTIONARY_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{


/* EN: Recognize the managed Dictionary receiver. / RU: Распознать управляемый Dictionary. */
bool dictionary_value(FVM_Context *, const FVM_Value &);


/* [GC:] EN: Read, update or erase a borrowed key without converting it to text.
 * RU: Прочитать, изменить или удалить заимствованный ключ без преобразования в строку. */
FVM_Result dictionary_read(FVM_Object &, const FVM_Value &, FVM_Value &, bool &);
FVM_Result dictionary_write(FVM_Object &, const FVM_Value &, const FVM_Value &);
void dictionary_erase(FVM_Object &, const FVM_Value &);


/* EN: Advance an enumeration cursor or fetch a key/value from its live entry.
 * RU: Переместить курсор перечисления или получить ключ либо значение живой записи. */
size_t dictionary_next(FVM_Object &, size_t);
FVM_Value dictionary_element(FVM_Object &, size_t, bool);
}
#endif

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep native Array elements and authored instance fields separate.
 * RU: Разделять нативные элементы Array и поля авторского экземпляра.
 */
#ifndef FVM_AVM2_ARRAY_INSTANCE_HPP
#define FVM_AVM2_ARRAY_INSTANCE_HPP
#include "flashvm/value.h"
#include "flashvm/avm2_api_profile.h"

class FVM_ExecutionWorkScope; /* Shared budget for prototype lookup. */

namespace fvm_avm2
{
class Script; /* Owner-thread movie and work budget. */


/* [GC:] EN: Borrow the authored slot table of array, or null for a plain Array
 * or another receiver. The collector traces the table through array's resource.
 * RU: Заимствовать таблицу полей array либо вернуть null для простого Array
 * или другого получателя. Сборщик удерживает таблицу через ресурс array. */
FVM_Object *array_instance_fields(const FVM_Object *array);


/* EN: Identify a sealed authored Array across movie domains.
 * RU: Определить запечатанный авторский Array в любом домене. */
bool sealed_array(FVM_Object &array);


/* [GC:] EN: Read a sealed Array index through its public prototype chain.
 * RU: Читать индекс запечатанного Array по открытой цепочке прототипов. */
FVM_Result read_sealed_array_element(FVM_ExecutionWorkScope &work, FVM_Object &array,
                                     unsigned long index, FVM_Value &out);


/* EN: Resolve Array constructor arguments. A single Number sets length.
 * Report a RangeError for a length outside uint32 or with a fractional part.
 * RU: Разобрать аргументы конструктора Array. Один Number задаёт длину.
 * Выдать RangeError при выходе за uint32 или дробной части длины. */
FVM_Result array_arguments(FVM_Context *context, size_t count, const FVM_Value *args,
                           unsigned long &length, bool &length_only);


/* [GC:] EN: Initialize the native Array part of a rooted instance. The caller
 * roots args. Populate new elements before publishing them on the owner thread.
 * RU: Инициализировать нативную часть удерживаемого экземпляра. Вызывающий
 * удерживает args. Подготовить новые элементы перед публикацией у владельца. */
FVM_Result initialize_array_base(Script &script, FVM_Object &array, size_t count, const FVM_Value *args);


/* EN: Check whether a counted public name is a native Array index.
 * RU: Проверить, обозначает ли открытое имя нативный индекс Array. */
bool array_index_name(const FVM_Value &name);


/* EN: Convert a plain Number key for a native Array to its exact public
 * index. A miss leaves the computed property on the general dispatch path.
 * RU: Преобразовать обычное число для нативного Array в точный публичный
 * индекс. При отказе остаётся общая диспетчеризация вычисляемого свойства. */
bool array_number_index(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key,
                        unsigned long &index);


/* [GC:] EN: Borrow an own data cell after checking visibility and excluding a binding.
 * The owner must use it before another operation can mutate the Array.
 * RU: Заимствовать видимую собственную ячейку данных без живой привязки.
 * Владелец использует её до любой операции, меняющей Array. */
const FVM_Value *array_own_cell(FVM_Object &array, unsigned long index);


/* EN: Resolve an inherited Array member from a verified public or AS3 name.
 * RU: Найти унаследованный член Array по проверенному открытому имени или имени AS3. */
bool array_native_member(const FVM_Value &name, FVM_AVM2ApiProfile level);


/* [GC:] EN: Read an inherited data property of an authored Array.
 * RU: Прочитать наследуемое свойство данных авторского Array. */
FVM_Result read_array_subclass(FVM_ExecutionWorkScope &work, const FVM_Value &receiver, const FVM_Value &name,
                               bool sealed, FVM_Value &out);
}
#endif

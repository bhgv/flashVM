/* Copyright (c) 2026 bhgv
 * [GC:] EN: Borrow numeric elements for callback-free AVM2 indexed access.
 * RU: Заимствовать числовые элементы для индексного доступа AVM2 без обратных вызовов.
 */
#ifndef FVM_AVM2_NUMERIC_INDEX_HPP
#define FVM_AVM2_NUMERIC_INDEX_HPP
#include "flashvm/standard.h"

namespace fvm_avm2
{


/* [GC:] EN: Admit an owner-local sequence while its shape cannot change.
 * RU: Проверить локальный контейнер на время неизменности его структуры. */
bool numeric_sequence(FVM_Context *context, const FVM_Value &receiver);


/* [GC:] EN: Borrow an existing plain Number from an admitted sequence, or null on miss.
 * RU: Заимствовать обычный Number из проверенного контейнера либо вернуть null при промахе. */
const double *sequence_read(FVM_Object *owner, double key);


/* [GC:] EN: Replace an existing plain Number after all guards. Null leaves the receiver intact.
 * RU: Заменить существующий Number после всех проверок. При null получатель не меняется. */
const double *sequence_write(FVM_Object *owner, double key, double value);
}
#endif

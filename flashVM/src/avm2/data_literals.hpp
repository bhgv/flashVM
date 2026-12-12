/* Copyright (c) 2026 bhgv
 * [GC:] EN: Assemble an AVM2 data array from rooted operands.
 * RU: Собирать массив данных AVM2 из удерживаемых операндов.
 */
#ifndef FVM_AVM2_DATA_LITERALS_HPP
#define FVM_AVM2_DATA_LITERALS_HPP
#include "flashvm/value.h"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* [GC:] EN: Copy count rooted values into own slots. A Ref is stored as a value.
 * Only publish out after all copies fit the current work budget.
 * RU: Скопировать count удерживаемых значений в собственные слоты как есть.
 * Выдать out после копирования в пределах текущего бюджета. */
FVM_Result packed_array(FVM_Context *context, FVM_ExecutionWorkScope &work, size_t count,
                        const FVM_Value *args, FVM_Value &out);
}
#endif

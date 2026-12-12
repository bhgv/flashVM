/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain dynamic receivers in captured ABC scope chains.
 * RU: Удерживать динамических получателей в цепочках областей ABC.
 */
#ifndef FVM_AVM2_WITH_SCOPE_HPP
#define FVM_AVM2_WITH_SCOPE_HPP
#include "names.hpp"

namespace fvm_avm2
{

/* EN: Identify a private scope marker. / RU: Распознать закрытую обёртку области. */
bool with_scope_value(const FVM_Value &value);


/* EN: Borrow the actual receiver behind a marked scope or the original value.
 * RU: Заимствовать получателя из обёртки области либо исходное значение. */
const FVM_Value &scope_receiver_value(const FVM_Value &value);


/* [GC:] EN: Allocate a private traced edge for a rooted dynamic receiver.
 * RU: Создать закрытую отслеживаемую ссылку на удерживаемого получателя. */
FVM_Result retain_with_scope(FVM_Context *context, const FVM_Value &receiver, FVM_Value &out);
}
#endif

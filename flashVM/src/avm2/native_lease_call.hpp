/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-local AVM2 access to an explicitly passed native lease.
 * RU: Доступ AVM2 к явно переданному lease в контексте владельца.
 */
#ifndef FVM_AVM2_NATIVE_LEASE_CALL_HPP
#define FVM_AVM2_NATIVE_LEASE_CALL_HPP
#include "../core/native_lease_internal.hpp"
#include "flashvm/value.h"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{

/* [GC:] EN: Invoke a rooted-or-borrowed lease Function using the common C
 * callback entry. context/function must name the same owner; receiver is
 * an object or null/undefined, count/args are the borrowed guest arguments,
 * available is the caller's remaining logical byte budget, depth is native
 * call depth, work is the shared execution budget and out receives the result.
 * Only the owner thread; no global lookup, reload or remote dispatch.
 * RU: Вызвать Function lease через общий вход C callback. context/function
 * одного владельца; receiver — объект или null/undefined; count/args —
 * заимствованные аргументы; available — оставшийся логический бюджет байтов;
 * depth — глубина, work — общий бюджет исполнения, out — результат.
 * Только поток владельца, без поиска имени, перезагрузки и удалённого вызова. */
FVM_Result invoke_native_lease(FVM_Context *context, FVM_Object *function,
    const FVM_Value &receiver, size_t count, const FVM_Value *args, size_t available,
    unsigned int depth, FVM_ExecutionWorkScope &work, FVM_Value &out);
}
#endif

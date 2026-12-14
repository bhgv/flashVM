/* Copyright (c) 2026 bhgv
 * EN: Hold weak event callbacks without prolonging their function or receiver lifetime.
 * RU: Удерживать слабые подписки без продления жизни функции или получателя.
 */
#ifndef FVM_AVM2_WEAK_LISTENER_HPP
#define FVM_AVM2_WEAK_LISTENER_HPP
#include "flashvm/value.h"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{
/* [GC:] EN: Make a wrapper for rooted callback. The wrapper owns weak edges only.
 * RU: Создать оболочку для удерживаемого обработчика. Оболочка хранит только слабые ссылки. */
FVM_Result make_weak_listener(FVM_Object &callback, FVM_Value &out);

/* EN: Query liveness or compare an observed callback in its owning context.
 * RU: Проверить достижимость либо сравнить наблюдаемый обработчик в его контексте. */
bool live_weak_listener(const FVM_Object &closure);
bool same_weak_listener(const FVM_Object &closure, const FVM_Object &callback);

/* [GC:] EN: Return the live callback, rebinding a method when only its receiver survived.
 * RU: Вернуть живой обработчик, восстанавливая привязку метода к уцелевшему получателю. */
FVM_Result weak_listener_function(FVM_Object &, FVM_ExecutionWorkScope &, FVM_Value &out);
}
#endif

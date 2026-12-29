/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain a verified callback with its owner, receiver and lexical domain.
 * RU: Удерживать проверенный обработчик с владельцем, получателем и лексическим доменом.
 */
#ifndef FVM_AVM2_BOUND_METHOD_HPP
#define FVM_AVM2_BOUND_METHOD_HPP
#include "activation.hpp"

namespace fvm_avm2
{

/* EN: Identify a verified bound script function in movie or report absence.
 * RU: Определить привязанную функцию movie либо вернуть признак отсутствия. */
size_t sampled_method(const FVM_AVM2Movie &movie, const FVM_Value &value);


/* [GC:] EN: Bind index in script's movie to receiver and return a traced method value.
 * RU: Связать метод index фильма script с receiver и вернуть управляемое значение. */
FVM_Result bind_method(Script &script, size_t index, const FVM_Value &receiver, FVM_Value &out);


/* [GC:] EN: Retain the name, original receiver and domain. Prototype functions accept the caller's receiver.
 * RU: Удержать имя, исходного получателя и домен. Функции прототипа принимают получателя из вызова. */
FVM_Result bind_core_method(Script &script, const FVM_Value &receiver, const FVM_Value &key, size_t arity,
                            FVM_Value &out, GlobalNative prototype = NoNative);


/* EN: Read the stored intrinsic arity, or NO_METHOD for an ABC method.
 * RU: Прочитать арность встроенного метода, для метода ABC вернуть NO_METHOD. */
size_t core_function_arity(const FVM_Object *function);


/* EN: Match an unbound intrinsic to its original domain, prototype and counted key.
 * RU: Сверить домен, прототип и ключ по длине у непривязанной встроенной функции. */
bool is_core_prototype_method(const FVM_AVM2Movie &movie, const FVM_Value &value,
                             GlobalNative prototype, const FVM_Value &key);


/* EN: Report whether the AVM2 function carries its original receiver.
 * RU: Определить, хранит ли функция AVM2 своего исходного получателя. */
bool function_is_bound(const FVM_Object *function);


/* EN: Borrow the object receiver of a rooted bound function.
 * RU: Заимствовать получателя удерживаемой привязанной функции. */
FVM_Object *bound_receiver(const FVM_Object *function);


/* [GC:] EN: Read the index and borrowed receiver of an unchanged same-plan class method wrapper.
 * RU: Прочитать индекс и заимствовать получателя неизменённой обёртки метода класса из того же плана. */
size_t sample_bound_method(const FVM_AVM2Movie &movie, FVM_Object &function, FVM_Object *&receiver);


/* [GC:] EN: Restore the verified class method index and receiver on an unpublished graph node.
 * The destination graph roots the new receiver and caller's movie. No script runs.
 * RU: Восстановить проверенный индекс и получателя метода класса в неопубликованном узле графа.
 * Граф удерживает получателя и фильм вызывающего. Сценарий не исполняется. */
FVM_Result restore_bound_method(const FVM_AVM2Movie &movie, FVM_Object &node, size_t index, FVM_Object &receiver);


/* EN: Compare exact Function identity or verified ABC receiver, domain and method.
 * RU: Сравнить идентичность Function или проверенных получателя, домена и метода ABC. */
bool same_method(const FVM_Object *first, const FVM_Object *second);


/* [GC:] EN: Borrow the verified code and captured scopes of a rooted function.
 * RU: Заимствовать план и захваченные области удерживаемой функции. */
FVM_Object *function_domain(const FVM_Object *function);
size_t function_index(const FVM_Object *function);
FVM_Value function_scope(const FVM_Object *function, size_t slot);


/* [GC:] EN: Invoke a same-context function value with rooted receiver and args.
 * Count, depth and available bytes follow Activation::invoke. Share work with the caller.
 * RU: Вызвать функцию текущего контекста с удерживаемыми receiver и args.
 * Число аргументов, глубина и лимит байтов соответствуют Activation::invoke. Бюджет work общий. */
FVM_Result invoke_function(FVM_Context *context, FVM_Object *function, const FVM_Value &receiver,
                           size_t count, const FVM_Value *args, size_t available, unsigned int depth,
                           FVM_ExecutionWorkScope &work, FVM_Value &out);


/* [GC:] EN: Invoke a rooted bound method from the owner event pump with event as sole argument.
 * RU: Вызвать удерживаемый метод из цикла событий владельца с аргументом event. */
FVM_Result deliver_method(FVM_Object *bound, const FVM_Value &event, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Invoke an owner-loop callback with rooted args and an optional receiver
 * for an unbound closure. Ignore a retired movie domain; owner-local lease
 * Functions have no ABC domain and use the shared gate (including revocation).
 * RU: Вызвать обработчик у владельца с удерживаемыми args и необязательным
 * получателем непривязанной функции. Пропустить выгруженный домен; lease
 * Function владельца не имеет домена ABC и использует общий шлюз, включая отзыв. */
FVM_Result deliver_function(FVM_Object *bound, size_t count, const FVM_Value *args, FVM_ExecutionWorkScope &work,
                           const FVM_Value *client = 0, FVM_Value *out = 0);


}
#endif

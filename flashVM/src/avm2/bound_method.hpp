/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain a verified callback with its owner, receiver and lexical domain.
 * RU: Удерживать проверенный обработчик с владельцем, получателем и лексическим доменом.
 */
#ifndef FVM_AVM2_BOUND_METHOD_HPP
#define FVM_AVM2_BOUND_METHOD_HPP
#include "activation.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Bind index in script's movie to receiver and return a traced method value.
 * RU: Связать метод index фильма script с receiver и вернуть управляемое значение. */
FVM_Result bind_method(Script &script, size_t index, const FVM_Value &receiver, FVM_Value &out);


/* EN: Compare receiver, domain and method identities for listener lookup.
 * RU: Сравнить идентификаторы получателя, домена и метода при поиске слушателя. */
bool same_method(const FVM_Object *first, const FVM_Object *second);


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


}
#endif

/* Copyright (c) 2026 bhgv
 * EN: Construct empty AS3 functions and instances from unbound closures.
 * RU: Создавать пустые функции AS3 и экземпляры непривязанных замыканий.
 */
#ifndef FVM_AVM2_FUNCTION_CONSTRUCTOR_HPP
#define FVM_AVM2_FUNCTION_CONSTRUCTOR_HPP
#include "names.hpp"

namespace fvm_avm2
{
class Script;


/* [GC:] EN: Allocate an empty callable. Source-string construction raises EvalError.
 * RU: Выделить пустую функцию. Компиляция строки вызывает EvalError. */
FVM_Result construct_empty_function(Script &, size_t count, FVM_Value &out);


/* [GC:] EN: Construct from function in script's context and call it with count args.
 * Use the available bytes and the current call depth. Return NOT_FOUND for a
 * non-function. Write out only on success.
 * RU: Создать объект из function в контексте script и вызвать её с count аргументами args.
 * Использовать бюджет available и глубину вызова depth. Для значения без функции
 * вернуть NOT_FOUND. Записать out только при успехе. */
FVM_Result construct_function_instance(Script &script, const FVM_Value &function, size_t count,
    const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out);


/* [GC:] EN: Read or create the instance prototype of an unbound AS3 closure.
 * RU: Прочитать или создать прототип экземпляра непривязанного замыкания AS3. */
FVM_Result read_function_instance_prototype(Script &, FVM_Object &, FVM_Value &out);


/* [GC:] EN: Store the prototype of an unbound closure, or report a read-only bound closure.
 * RU: Сохранить прототип непривязанной функции или сообщить о неизменяемом прототипе связанной функции. */
FVM_Result write_function_instance_prototype(FVM_Context *, FVM_Object &, const FVM_Value &);
}
#endif

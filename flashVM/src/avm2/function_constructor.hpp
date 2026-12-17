/* Copyright (c) 2026 bhgv
 * EN: Construct the native empty AS3 function and its ordinary instances.
 * RU: Создавать пустую нативную функцию AS3 и её обычные экземпляры.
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


/* [GC:] EN: Construct an ordinary object from an empty function's current prototype.
 * Return NOT_FOUND for other kinds of callable.
 * RU: Создать обычный объект по прототипу пустой функции.
 * Для других функций вернуть NOT_FOUND. */
FVM_Result construct_empty_instance(Script &, const FVM_Value &, FVM_Value &out);


/* [GC:] EN: Read or create the instance prototype of an unbound AS3 closure.
 * RU: Прочитать или создать прототип экземпляра непривязанного замыкания AS3. */
FVM_Result read_function_instance_prototype(Script &, FVM_Object &, FVM_Value &out);


/* [GC:] EN: Store the prototype of an unbound closure, or report a read-only bound closure.
 * RU: Сохранить прототип непривязанной функции или сообщить о неизменяемом прототипе связанной функции. */
FVM_Result write_function_instance_prototype(FVM_Context *, FVM_Object &, const FVM_Value &);
}
#endif

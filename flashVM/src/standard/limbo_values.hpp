/* Copyright (c) 2026 bhgv
 * EN: Native value construction used by the AS2 Limbo expression lowering.
 * RU: Построение значений для выражений Limbo в AS2.
 */
#ifndef FVM_LIMBO_VALUES_HPP
#define FVM_LIMBO_VALUES_HPP
#include "flashvm/value.h"


/* [GC:] EN: Build a private readonly namespace in the installing owner context.
 * RU: Создать закрытое пространство только для чтения у владельца установки. */
FVM_Result fvm_limbo_namespace(FVM_Context *context, FVM_Value *out);


/* EN: Create an empty Table for a zero-argument constructor call.
 * RU: Создать пустую таблицу вызовом конструктора без аргументов. */
FVM_Result fvm_limbo_new_table(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);


/* EN: Translate known value constructor callbacks to stable graph identifiers.
 * RU: Преобразовать известные конструкторы в стабильные идентификаторы графа. */
unsigned long fvm_limbo_callback_id(FVM_NativeFunction callback);


/* EN: Restore a known value constructor from its stable graph identifier.
 * RU: Восстановить известный конструктор по стабильному идентификатору графа. */
FVM_NativeFunction fvm_limbo_callback(unsigned long id);
#endif

/* Copyright (c) 2026 bhgv
 * EN: Install the AS Table prototype while retaining exact numeric and named keys.
 * RU: Установка прототипа AS Table с точными числовыми и строковыми ключами.
 */
#ifndef FVM_STANDARD_TABLE_METHODS_HPP
#define FVM_STANDARD_TABLE_METHODS_HPP /* Header guard / Защита заголовка. */
#include "flashvm/value.h"


/* [GC:] EN: Stage the Table class and prototype in the installing context.
 * RU: Подготовить класс Table и его прототип в контексте установки. */
FVM_Result fvm_table_class(FVM_Context *, FVM_Object *function_prototype, FVM_Value *);


/* [GC:] EN: Create one empty Table with the installed prototype when available.
 * RU: Создать пустой Table и подключить установленный прототип. */
FVM_Result fvm_table_new(FVM_Context *, FVM_Object **);


/* EN: Recognize the built-in prototype shape after the graph codec copies it.
 * RU: Распознать встроенный прототип после копирования кодеком графов. */
bool fvm_table_prototype(const FVM_Object *object);


/* EN: Recognize a local Table cursor via the native method that retains its state.
 * RU: Распознать локальный курсор Table по нативному методу, удерживающему его состояние. */
bool fvm_table_iterator(const FVM_Object *object);


/* EN: Convert known Table callbacks to and from stable worker graph IDs.
 * RU: Преобразовать обработчики Table в устойчивые ID графа потока и обратно. */
unsigned long fvm_table_callback_id(FVM_NativeFunction);
FVM_NativeFunction fvm_table_callback(unsigned long);
#endif

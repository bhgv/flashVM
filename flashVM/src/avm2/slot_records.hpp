/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share native sealed record classes and their managed typed fields.
 * RU: Общие нативные закрытые классы-записи и их управляемые типизированные поля.
 */
#ifndef FVM_AVM2_SLOT_RECORDS_HPP
#define FVM_AVM2_SLOT_RECORDS_HPP
#include "names.hpp"

namespace fvm_avm2
{
/* EN: Identify a record class and get its ABC type or qualified name.
 * RU: Определить класс записи и получить его тип ABC либо полное имя. */
bool record_class(GlobalNative id);
Type record_type(GlobalNative id);
const char *record_class_name(GlobalNative id);
GlobalNative record_value_id(FVM_Context *context, const FVM_Value &value);

/* [GC:] EN: Construct a record from borrowed args and return the new value.
 * RU: Создать запись из заимствованных args и вернуть новое значение. */
FVM_Result construct_record(FVM_Context *context, GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);

/* [GC:] EN: Read or coerce a public field on the rooted receiver. Other receivers return NOT_FOUND.
 * RU: Прочитать или преобразовать открытое поле. Для других получателей вернуть NOT_FOUND. */
FVM_Result read_record(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out);
FVM_Result write_record(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, const FVM_Value &value);

/* EN: Detect a supported record clone and copy its fields into an independent value.
 * RU: Распознать поддерживаемый метод clone и скопировать поля в отдельное значение. */
bool record_clone(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name);
FVM_Result clone_record(FVM_Object &record, size_t count, FVM_Value &out);
}
#endif

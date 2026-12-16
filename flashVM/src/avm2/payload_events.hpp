/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native Player 9 event subclasses with text, status and activity data.
 * RU: Нативные подклассы событий Player 9 с текстом, статусом и активностью.
 */
#ifndef FVM_AVM2_PAYLOAD_EVENTS_HPP
#define FVM_AVM2_PAYLOAD_EVENTS_HPP
#include "names.hpp"

namespace fvm_avm2
{

/* EN: Identify a supported payload class, its native type and direct parent.
 * RU: Определить класс с данными, его нативный тип и прямого родителя. */
bool payload_event_class(GlobalNative id);
Type payload_event_type(GlobalNative id);
const char *payload_event_name(GlobalNative id);
GlobalNative payload_event_parent(GlobalNative id);

/* EN: Resolve a rooted event's concrete payload class and test native inheritance.
 * RU: Определить конкретный класс удерживаемого события и проверить наследование. */
GlobalNative payload_event_id(const FVM_Object &event);
bool payload_event_matches(const FVM_Object &event, Type type);

/* [GC:] EN: Initialize constructor fields on a rooted event and adjust subclass clone defaults.
 * RU: Заполнить поля конструктора удерживаемого события и учесть значения по умолчанию при копии. */
size_t payload_event_arity(GlobalNative id);
FVM_Result init_payload_event(FVM_Object &event, GlobalNative id, size_t count, const FVM_Value *args);
void reset_payload_clone(FVM_Object &event);

/* [GC:] EN: Expose the subclass's static constants, fields and string representation.
 * RU: Предоставить статические константы, поля и строковое представление подкласса. */
FVM_Result read_payload_constant(GlobalNative id, const FVM_Value &name, FVM_Value &out);
FVM_Result read_payload_event(FVM_Object &event, const FVM_Value &name, FVM_Value &out);
FVM_Result write_payload_event(FVM_Object &event, const FVM_Value &name, const FVM_Value &value);


/* EN: Look up a Player 9 payload field's declared type and writable flag.
 * RU: Получить объявленный тип поля данных Player 9 и признак доступности записи. */
Type payload_event_field_type(GlobalNative id, const FVM_Value &name, bool &writable);
}
#endif

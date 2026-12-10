/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read AVM2 class identities and instance storage on the VM owner.
 * RU: Читать объекты классов и хранилища экземпляров AVM2 в потоке владельца.
 */
#ifndef FVM_AVM2_INSTANCE_HPP
#define FVM_AVM2_INSTANCE_HPP
#include "initializer.hpp"

namespace fvm_avm2
{


/* [GC:] EN: A view of private per-instance slots and their verified class descriptor.
 * RU: Представление закрытых слотов экземпляра и проверенного описания класса. */
struct Instance
{
    FVM_Object *storage; /* Borrowed managed slot table, held by the receiver. */
    size_t index;       /* Domain class index or FVM_AVM2_NO_CLASS. */
};


/* EN: Resolve an exact authored class value owned by movie, or return no class.
 * RU: Найти точный объект класса из movie или вернуть отсутствие класса. */
size_t class_index(const FVM_AVM2Movie &movie, const FVM_Value &value);


/* EN: Borrow the verified private state of a same-domain instance.
 * RU: Заимствовать проверенное закрытое состояние экземпляра данного домена. */
Instance instance(const FVM_AVM2Movie &movie, const FVM_Value &value);


/* EN: Check whether value is an intrinsic display node from this movie's dictionary.
 * RU: Проверить, принадлежит ли нативный клип value словарю данного фильма. */
bool display_node(const FVM_AVM2Movie &movie, const FVM_Value &value);


/* [GC:] EN: Allocate and publish slots on clip before its constructor runs.
 * RU: Выделить и опубликовать слоты clip перед выполнением конструктора. */
FVM_Result init_instance(FVM_AVM2Movie &movie, FVM_Object *clip, size_t index, FVM_ExecutionWorkScope &work);


/* EN: Find a single matching QName in klass, preserving private namespace identity.
 * RU: Найти единственный подходящий QName в klass с учётом закрытых пространств. */
FVM_Result find_member(const FVM_AVM2Movie &movie, const Class &klass, const Property &name,
                        const InstanceMember *&out);


/* EN: Read the current value or implicit typed default of a verified instance field.
 * RU: Прочитать значение либо неявный типизированный стандарт поля экземпляра. */
FVM_Value get_field(const FVM_AVM2Movie &movie, const Instance &instance, size_t slot);


/* [GC:] EN: Coerce and publish one instance field, honoring the first-write const rule.
 * RU: Преобразовать и опубликовать поле экземпляра с правилом первой записи const. */
FVM_Result set_field(const FVM_AVM2Movie &movie, const Instance &instance, size_t slot, const FVM_Value &value, bool init);


/* EN: Mark one native base construction attempt, rejecting repeated or unrelated calls.
 * RU: Учесть создание нативной базы, отклоняя повторные или посторонние вызовы. */
FVM_Result construct_base(const FVM_AVM2Movie &movie, size_t klass, const FVM_Value &receiver);


/* EN: Report completion of the native super call for an instance.
 * RU: Проверить завершение вызова нативной базы super у экземпляра. */
bool base_constructed(const Instance &instance);
}
#endif

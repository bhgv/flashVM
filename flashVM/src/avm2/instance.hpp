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


/* EN: Read an own public dynamic name, returning NOT_FOUND on absence.
 * RU: Прочитать собственное публичное динамическое имя, при отсутствии вернуть NOT_FOUND. */
FVM_Result read_dynamic(FVM_Object *storage, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Store a rooted value in the instance's separate counted property map.
 * RU: Сохранить удерживаемое значение отдельно от фиксированных слотов экземпляра. */
FVM_Result write_dynamic(FVM_Context *context, FVM_Object *storage, const FVM_Value &name, const FVM_Value &value);


/* EN: Remove a public dynamic name without affecting the instance's fixed slots.
 * RU: Удалить публичное динамическое имя, сохраняя фиксированные слоты экземпляра. */
FVM_Result delete_dynamic(FVM_Object *storage, const FVM_Value &name);


/* EN: Check whether value is an intrinsic display node from this movie's dictionary.
 * RU: Проверить, принадлежит ли нативный клип value словарю данного фильма. */
bool display_node(const FVM_AVM2Movie &movie, const FVM_Value &value);


/* [GC:] EN: Publish fields of every class in the lineage before the constructor runs.
 * RU: Опубликовать поля всех классов иерархии перед выполнением конструктора. */
FVM_Result init_instance(FVM_AVM2Movie &movie, FVM_Object *receiver, size_t index, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Initialize the explicit defaults of layout in the rooted slot storage.
 * RU: Записать явные значения по умолчанию layout в удерживаемое хранилище слотов. */
FVM_Result initialize_fields(const FVM_AVM2Movie &movie, FVM_Object *storage, const MemberLayout &layout,
                             FVM_ExecutionWorkScope &work);


/* EN: Check the owner and receiver of a declared AVM2 method, excluding initializers.
 * RU: Проверить владельца и получателя метода AVM2, исключая инициализаторы. */
bool class_method_receiver(const FVM_AVM2Movie &movie, size_t method, const FVM_Value &receiver);


/* EN: Read the current value or typed default of slot in class or instance storage.
 * RU: Прочитать значение или типизированное значение по умолчанию слота класса или экземпляра. */
FVM_Value get_field(const FVM_AVM2Movie &movie, const FVM_Object *storage, size_t slot);


/* [GC:] EN: Coerce and publish one field, honoring the first-write const rule.
 * RU: Преобразовать и опубликовать поле с правилом первой записи const. */
FVM_Result set_field(const FVM_AVM2Movie &movie, FVM_Object *storage, size_t slot, const FVM_Value &value, bool init);


/* [GC:] EN: Coerce a value to a built-in or same-domain authored reference type.
 * RU: Преобразовать значение во встроенный или авторский ссылочный тип того же домена. */
FVM_Result coerce_linked(const FVM_AVM2Movie &movie, FVM_Value &value, Type type, size_t klass);
}
#endif

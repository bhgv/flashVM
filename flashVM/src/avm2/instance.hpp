/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read AVM2 class identities and instance storage on the VM owner.
 * RU: Читать объекты классов и хранилища экземпляров AVM2 в потоке владельца.
 */
#ifndef FVM_AVM2_INSTANCE_HPP
#define FVM_AVM2_INSTANCE_HPP
#include "initializer.hpp"

namespace fvm_avm2
{
class Script; /* Calling script and lookup budget for a typed assignment. */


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


/* [GC:] EN: Borrow token's immediate authored base, using the restored plan for worker tokens.
 * RU: Заимствовать прямую авторскую базу token из объекта либо из восстановленного плана потока. */
FVM_Object *class_base_token(const FVM_AVM2Movie &movie, size_t index, const FVM_Object &token);


/* [GC:] EN: Find the exact class token for index in the rooted receiver's instance lineage.
 * RU: Найти точный объект класса index в цепочке удерживаемого экземпляра. */
FVM_Object *instance_class_token(const FVM_AVM2Movie &movie, const Instance &receiver, size_t index);


/* [GC:] EN: Borrow the declaring capture of method on rooted receiver. Alternate captures
 * are copied into caller-owned storage. Set count to zero for an incompatible receiver.
 * RU: Заимствовать области метода method по удерживаемому receiver. Дополнительный захват
 * скопировать в storage вызывающего. При несовместимом получателе записать ноль в count. */
const FVM_Value *class_method_scope(const FVM_AVM2Movie &movie, size_t method, const FVM_Value &receiver,
                                    fvm_detail::vector<FVM_Value> &storage, size_t &count);


/* EN: Borrow the verified private state of a same-domain instance.
 * RU: Заимствовать проверенное закрытое состояние экземпляра данного домена. */
FVM_AVM2Movie *instance_domain(FVM_Context *, const FVM_Value &);
Instance instance(const FVM_AVM2Movie &movie, const FVM_Value &value);


/* [GC:] EN: Use a fixed public trait of a rooted Object subclass in domain.
 * For a property, zero arguments read and one argument writes. Share the
 * calling activation's work, depth and memory limits. No dynamic lookup.
 * RU: Обратиться к объявленному публичному члену удерживаемого наследника
 * Object в domain. Для свойства нет аргументов при чтении, один при записи.
 * Разделить бюджет вызова, глубины и памяти. Без динамического поиска. */
FVM_Result invoke_public_instance(FVM_Context *context, FVM_AVM2Movie &domain, const FVM_Value &receiver,
                                  const char *name, bool property, size_t count, const FVM_Value *args,
                                  size_t available, unsigned int depth, FVM_ExecutionWorkScope &work, FVM_Value &out);


/* [GC:] EN: Access a declared public string name on a foreign class token or instance.
 * The caller roots receiver, key and assigned, if set. Share its budget and call depth.
 * Return NOT_FOUND when the receiver or name needs ordinary property dispatch.
 * RU: Обратиться к объявленному публичному имени чужого класса или экземпляра.
 * Вызывающий удерживает receiver, key и переданный assigned. Используются его бюджет
 * и глубина вызова. Вернуть NOT_FOUND для обычного обращения к свойству. */
FVM_Result access_foreign_member(Script &caller, const FVM_Value &receiver, const FVM_Value &key,
                                 const FVM_Value *assigned, size_t available, unsigned int depth, FVM_Value &out);


/* EN: Walk the native chain above value, charging every link to work.
 * RU: Пройти нативную цепочку над value, учитывая каждую ссылку в бюджете work. */
FVM_Result has_native_prototype(FVM_Object &value, const FVM_Object *prototype,
                                FVM_ExecutionWorkScope &work, bool &matches);


/* [GC:] EN: Test whether value reaches constructor's prototype through its
 * class or delegate chain. The caller roots both operands and bounds work.
 * Invalid constructors raise TypeError. Set matches only on success.
 * RU: Проверить путь value к прототипу constructor по цепочке классов или
 * делегатов. Вызывающий удерживает операнды и ограничивает работу через work.
 * Недопустимый конструктор вызывает TypeError. Записать matches при успехе. */
FVM_Result prototype_membership(const FVM_AVM2Movie &movie, const FVM_Value &value, const FVM_Value &constructor,
                                 FVM_ExecutionWorkScope &work, bool &matches);


/* EN: Read an own public dynamic name, returning NOT_FOUND on absence.
 * RU: Прочитать собственное публичное динамическое имя, при отсутствии вернуть NOT_FOUND. */
FVM_Result read_dynamic(FVM_Object *storage, const FVM_Value &name, FVM_Value &out);


/* EN: Report the presence of a counted own dynamic name without reading its value.
 * RU: Сообщить о наличии собственного динамического имени без чтения значения. */
FVM_Result has_dynamic(FVM_Object *storage, const FVM_Value &name, bool &present);


/* [GC:] EN: Capture a public mutable supported slot of a class or instance, or
 * an own dynamic property, using the rooted receiver and key in args.
 * RU: Захватить поддерживаемый открытый изменяемый слот класса или экземпляра либо
 * собственное динамическое свойство по удерживаемым получателю и ключу args. */
FVM_Result capture_member_reference(FVM_Context *context, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Store a rooted value in the instance's separate counted property map.
 * RU: Сохранить удерживаемое значение отдельно от фиксированных слотов экземпляра. */
FVM_Result write_dynamic(FVM_Context *context, FVM_Object *storage, const FVM_Value &name, const FVM_Value &value);


/* EN: Remove a public dynamic name without affecting the instance's fixed slots.
 * RU: Удалить публичное динамическое имя, сохраняя фиксированные слоты экземпляра. */
FVM_Result delete_dynamic(FVM_Object *storage, const FVM_Value &name);


/* EN: Check whether value is an intrinsic display node of this movie's dictionary or bound timeline.
 * RU: Проверить, принадлежит ли нативный клип value словарю или связанной шкале данного фильма. */
bool display_node(const FVM_AVM2Movie &movie, const FVM_Value &value);


/* [GC:] EN: Publish fields from the exact rooted class token's lineage before construction.
 * RU: Опубликовать поля цепочки точного удерживаемого объекта класса перед конструктором. */
FVM_Result init_instance(FVM_AVM2Movie &movie, FVM_Object *receiver, size_t index, const FVM_Value &token,
                         FVM_ExecutionWorkScope &work);


/* [GC:] EN: Initialize the explicit defaults of layout in the rooted slot storage.
 * RU: Записать явные значения по умолчанию layout в удерживаемое хранилище слотов. */
FVM_Result initialize_fields(const FVM_AVM2Movie &movie, FVM_Object *storage, const MemberLayout &layout,
                             FVM_ExecutionWorkScope &work);


/* EN: Check the owner and receiver of a declared AVM2 method, excluding initializers.
 * RU: Проверить владельца и получателя метода AVM2, исключая инициализаторы. */
bool class_method_receiver(const FVM_AVM2Movie &movie, size_t method, const FVM_Value &receiver);


/* [GC:] EN: Allocate class index and its rooted scope of count values within available bytes.
 * RU: Создать класс index и удерживаемую область из count значений в пределах available. */
FVM_Result allocate_class(FVM_AVM2Movie &movie, size_t index, size_t count, size_t available, FVM_Object *&out);


/* [GC:] EN: Borrow an entered slot in rooted storage, or null before its first write.
 * RU: Заимствовать записанный слот из удерживаемого storage либо вернуть null до записи. */
const FVM_Value *stored_field(const FVM_Object *storage, size_t slot);

/* [GC:] EN: Borrow an entered Number in already verified instance storage on the heap owner.
 * RU: Заимствовать существующее поле Number из проверенного хранилища экземпляра у владельца кучи. */
FVM_Value *stored_number_field(FVM_Object &storage, size_t slot);


/* [GC:] EN: Capture a verified public mutable field in movie and storage.
 * Materialize the initial slot value when needed and respect worker isolation.
 * RU: Захватить проверенное открытое изменяемое поле в movie и storage. При необходимости
 * записать начальное значение слота и сохранить изоляцию потока. */
FVM_Result capture_field(const FVM_AVM2Movie &movie, FVM_Object &storage, size_t slot, FVM_Value &out);


/* [GC:] EN: Capture index in storage with the conversion specified by field in movie.
 * RU: Захватить index в storage с приведением типа поля field в movie. */
FVM_Result capture_slot_ref(const FVM_AVM2Movie &movie, FVM_Object &storage,
                            unsigned long index, size_t field, FVM_Value &out);


/* [GC:] EN: Restore one entered, previously checked slot in rooted storage.
 * RU: Восстановить записанное проверенное поле в удерживаемом storage. */
void restore_field(FVM_Object *storage, size_t slot, const FVM_Value &value);


/* EN: Read a slot or typed default. An omitted worker field returns UNSUPPORTED.
 * RU: Прочитать слот или значение по умолчанию. Пропущенное поле потока даёт UNSUPPORTED. */
FVM_Result read_field(const FVM_AVM2Movie &movie, FVM_Object *storage, size_t slot, FVM_Value &out);


/* [GC:] EN: Coerce and publish one field, honoring the first-write const rule.
 * RU: Преобразовать и опубликовать поле с правилом первой записи const. */
FVM_Result set_field(Script &script, FVM_Object *storage, size_t slot, const FVM_Value &value, bool init);


/* [GC:] EN: Coerce a value to a built-in or same-domain authored reference type.
 * An imported class admits null defaults without any domain lookup.
 * RU: Преобразовать значение во встроенный или авторский ссылочный тип того же домена.
 * Для импортированного класса допустить пустое умолчание без поиска в домене. */
FVM_Result coerce_linked(const FVM_AVM2Movie &movie, FVM_Value &value, Type type, size_t klass);


/* [GC:] EN: Coerce a rooted assignment value to a verified slot type before publishing it.
 * Check external classes against the visible declaring plan using script's budget.
 * RU: Преобразовать удерживаемое значение к проверенному типу слота до записи.
 * Внешний класс проверяется по видимому плану объявления с бюджетом script. */
FVM_Result coerce_slot(Script &script, const Slot &slot, FVM_Value &value);
}
#endif

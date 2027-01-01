/* Copyright (c) 2026 bhgv
 * [GC:] EN: Recognize the core-owned gate of a revocable native Function.
 * RU: Распознавать принадлежащий ядру шлюз отзываемой нативной Function.
 */
#ifndef FVM_NATIVE_LEASE_INTERNAL_HPP
#define FVM_NATIVE_LEASE_INTERNAL_HPP
struct FVM_Object;
struct FVM_Context;


/* [GC:] EN: Release only revoked broker roots on the owning thread after a batch.
 * RU: После отзыва группы снять только её корни в брокере в потоке владельца. */
void fvm_native_lease_retire_exports(FVM_Context *context);


/* [GC:] EN: Check the borrowed Function and its traced anchor by identity.
 * True even after revocation, while the saved Function is rooted. Does not
 * consult global names or call module code. Owner thread only.
 * RU: Проверить идентичность заимствованной Function и удерживаемого anchor.
 * Истина и после отзыва, пока Function удерживается. Без поиска глобального
 * имени и исполнения модуля; только поток владельца. */
bool fvm_native_lease_function(const FVM_Object *function);


/* EN: Recognize a live lease without invoking it. Use only a rooted Function
 * on its owner thread. RU: Проверить живой lease без вызова; только
 * удерживаемая Function в потоке владельца. */
bool fvm_native_lease_active(const FVM_Object *function);


/* [GC:] EN: Mark one private AIR dispatcher before exposing its proxy. The
 * flag lives on the core anchor, without retaining any extension data.
 * RU: Отметить частный диспетчер AIR до выдачи объекта. Флаг хранится
 * в ядре без удержания данных расширения. */
void fvm_native_lease_mark_air_call(FVM_Object *function);


/* EN: Identify an AIR call even after revocation, including saved references.
 * RU: Узнать вызов AIR даже после отзыва, в том числе через ссылку. */
bool fvm_native_lease_air_call(const FVM_Object *function);


/* [GC:] EN: Only the core's private binding destructor can retire on a worker.
 * RU: Только собственный деструктор привязки допустим в потоке освобождения. */
bool fvm_native_lease_leaf_release(const FVM_Object &object);
#endif

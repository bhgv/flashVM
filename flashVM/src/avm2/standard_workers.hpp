/* Copyright (c) 2026 bhgv
 * [GC:] EN: Standard FP11.4 Worker domain facade, independent of FlashVM Async.
 * RU: Представление стандартного домена Worker FP11.4, отдельно от FlashVM Async.
 */
#ifndef FVM_AVM2_STANDARD_WORKERS_HPP
#define FVM_AVM2_STANDARD_WORKERS_HPP
#include "names.hpp"

namespace fvm_avm2
{
class StandardWorkers; /* Owner-local binding to an isolated native group. */
class Script; /* Declaring caller and budget. */


/* EN: Identify standard Worker classes, including constant-only WorkerState.
 * RU: Распознать классы Worker, включая класс констант WorkerState. */
bool standard_worker_class(GlobalNative id);


/* EN: Resolve class metadata outside the legacy indexed library registry.
 * RU: Разрешить метаданные класса вне прежнего индексированного реестра. */
bool standard_worker_name(const FVM_Value &name, unsigned int packages, Name &out);
const char *standard_worker_class_name(GlobalNative id);
Type standard_worker_type(GlobalNative id);


/* EN: Check active caller profile, not the receiver's declaring plan.
 * RU: Проверить профиль вызывающего, а не план объявления получателя. */
bool standard_worker_admitted(FVM_Context *context, GlobalNative id = NoNative);


/* EN: Identify constructible synchronization classes.
 * RU: Распознать конструируемые классы синхронизации. */
bool standard_sync_class(GlobalNative id);
FVM_Result construct_standard_sync(FVM_Context *context, GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


/* EN: Detect a fixed trait or arity without touching the native registry.
 * RU: Распознать фиксированный трейт или арность без доступа к нативному реестру. */
bool standard_worker_member(GlobalNative id, bool instance, const FVM_Value &key);
size_t standard_worker_arity(GlobalNative id, const FVM_Value &key);


/* [GC:] EN: Read class or instance members, allocate owner-local facades lazily.
 * RU: Прочитать члены класса/экземпляра; лениво создать представления владельца. */
FVM_Result read_standard_worker(FVM_Context *context, const FVM_Value &receiver,
    GlobalNative id, bool instance, const FVM_Value &key, FVM_Value &out);


/* [GC:] EN: Dispatch a rooted receiver's method under the active caller budget.
 * RU: Вызвать метод удерживаемого получателя с бюджетом текущего вызывающего. */
FVM_Result call_standard_worker(Script &script, const FVM_Value &receiver,
    GlobalNative id, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Queue/dispatch changed states on the owner only; never call guest code under a group lock.
 * RU: Доставлять изменения состояния только владельцу; не вызывать гостевой код под lock группы. */
FVM_Result poll_standard_workers(FVM_Context *context, int &pending);


/* [GC:] EN: On primordial teardown stop/join children before deleting group storage.
 * Child cleanup drops only its local pinned facades. Call outside guest activation.
 * RU: При завершении первичного контекста остановить/join детей до удаления группы.
 * Дочерний контекст освобождает только свои корни. Вызывать вне активации гостя. */
void close_standard_workers(FVM_Context *context);


/* [GC:] EN: Retire a primordial registry after successful root replacement.
 * RU: Удалить первичный реестр после успешной замены корня. */
void reset_standard_workers(FVM_Context *context);
}
#endif

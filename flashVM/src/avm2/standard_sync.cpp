/* Copyright (c) 2026 bhgv
 * [GC:] EN: Construct, validate and materialize group-local synchronization identities.
 * RU: Создание, проверки и материализация идентификаторов синхронизации группы.
 */
#include "standard_sync.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "abc_ids.h"
#include "flashvm/gc.h"
#include <memory>

namespace fvm_avm2
{

/* EN: Identify either synchronization class by its native ID.
 * RU: Распознать класс синхронизации по нативному ID. */
bool standard_sync_class(GlobalNative id)
{
    return id == NativeStandardMutex || id == NativeStandardCondition;
}


/* EN: Initialize an unpublished type/association with no owner.
 * RU: Инициализировать неопубликованный тип/связь без владельца. */
StandardSyncRecord::StandardSyncRecord(GlobalNative type, size_t associated)
    : kind(type), index(StandardSyncLimit), mutex_id(associated), owner(StandardWorkerLimit), depth(0)
{
}


/* EN: Return stable record for object in session, without dereferencing foreign heaps.
 * RU: Вернуть запись объекта сессии, не обращаясь к другим кучам. */
StandardSyncRecord *standard_sync_record(StandardWorkers &session, FVM_Object *object)
{
    StandardWorkerLock lock(*session.group);
    for (size_t i = 0; object && i < session.group->sync_count; ++i)
    {
        if (session.sync_facades[i] == object)
        {
            return session.group->sync_records[i];
        }
    }
    return 0;
}


/* [GC:] EN: Check ID/profile, return exact pinned identity in context; allocation after unlock.
 * RU: Проверить ID/профиль, вернуть локальный удерживаемый объект; выделение после unlock. */
FVM_Result standard_sync_facade(FVM_Context *context, StandardWorkers &session, size_t id, FVM_Value &out)
{
    GlobalNative kind = NoNative;
    {
        StandardWorkerLock lock(*session.group);
        if (id >= session.group->sync_count)
        {
            return FVM_NOT_FOUND;
        }
        kind = session.group->sync_records[id]->kind;
    }
    if (!standard_worker_admitted(context, kind))
    {
        return raise_error(context, NativeReferenceError, "Synchronization requires FP11.5", FVM_AVM2_SEALED_READ_ERROR);
    }
    return standard_worker_local_facade(context, kind, session.sync_facades[id], out);
}


/* [GC:] EN: Construct Mutex() or Condition(mutex), validating count and exact local association.
 * Publish native entry only after a successful local allocation; no heap references in the group.
 * RU: Создать Mutex() либо Condition(mutex) с проверкой арности и локальной связи.
 * Публиковать запись только после успешного выделения; группа не хранит ссылки на кучу. */
FVM_Result construct_standard_sync(FVM_Context *context, GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (!standard_worker_admitted(context, id))
    {
        return raise_error(context, NativeReferenceError, "Synchronization requires FP11.5", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (count != (id == NativeStandardMutex ? 0U : 1U))
    {
        return raise_error(context, NativeArgumentError, "Wrong synchronization constructor argument count", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    StandardWorkers *session = 0;
    FVM_Result result = standard_worker_session(context, session);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t associated = StandardSyncLimit;
    if (id == NativeStandardCondition)
    {
        StandardSyncRecord *mutex = args[0].type == FVM_VALUE_OBJECT ? standard_sync_record(*session, args[0].object) : 0;
        if (!mutex || mutex->kind != NativeStandardMutex)
        {
            return raise_error(context, NativeArgumentError, "Condition requires a local Mutex", 2004);
        }
        associated = mutex->index;
    }
    std::auto_ptr<StandardSyncRecord> entry(new StandardSyncRecord(id, associated));
    FVM_Object *facade = 0;
    result = standard_worker_local_facade(context, id, facade, out);
    if (result != FVM_OK)
    {
        return result;
    }
    {
        StandardWorkerLock lock(*session->group);
        if (session->group->sync_count < StandardSyncLimit)
        {
            const size_t index = session->group->sync_count++;
            entry->index = index;
            session->group->sync_records[index] = entry.release();
            session->sync_facades[index] = facade;
            return FVM_OK;
        }
    }
    fvm_gc_unpin(context, facade);
    fvm_value_undefined(&out);
    return FVM_OUT_OF_MEMORY;
}


/* EN: Return public method length for the given class/key, or no-method marker.
 * RU: Вернуть length публичного метода класса по имени либо признак отсутствия. */
size_t standard_sync_arity(GlobalNative id, const FVM_Value &key)
{
    if (id == NativeStandardMutex)
    {
        return core_name(key, "lock") || core_name(key, "tryLock") || core_name(key, "unlock") ? 0 : FVM_AVM2_NO_METHOD;
    }
    if (id == NativeStandardCondition)
    {
        if (core_name(key, "wait"))
        {
            return 1;
        }
        if (core_name(key, "notify") || core_name(key, "notifyAll"))
        {
            return 0;
        }
    }
    return FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Resolve condition's exact associated mutex; stale or wrong receiver raises an error.
 * RU: Разрешить связанный mutex условия; устаревший либо неверный объект вызывает ошибку. */
FVM_Result read_standard_sync(FVM_Context *context, StandardWorkers &session, const FVM_Value &receiver, FVM_Value &out)
{
    StandardSyncRecord *condition = standard_sync_record(session, receiver.object);
    if (!condition || condition->kind != NativeStandardCondition)
    {
        return raise_error(context, NativeReferenceError, "Invalid Condition", FVM_AVM2_SEALED_READ_ERROR);
    }
    return standard_sync_facade(context, session, condition->mutex_id, out);
}
}

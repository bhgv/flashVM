/* Copyright (c) 2026 bhgv
 * EN: Stable native synchronization records and owner-local AVM2 facades.
 * RU: Стабильные нативные записи синхронизации и локальные объекты AVM2.
 */
#ifndef FVM_AVM2_STANDARD_SYNC_HPP
#define FVM_AVM2_STANDARD_SYNC_HPP
#include "standard_worker_state.hpp"

namespace fvm_avm2
{

/* EN: One ordered queue of distinct group worker IDs, guarded by the group lock.
 * RU: Упорядоченная очередь различных ID worker под lock группы. */
struct StandardSyncQueue
{
    size_t ids[StandardWorkerLimit]; /* Waiter IDs / ID ожидающих. */
    size_t count;                  /* Occupied prefix / Занятая часть. */
    StandardSyncQueue() : count(0) {}
    bool contains(size_t id) const;
    void append(size_t id);
    void remove(size_t id);
};


/* EN: Native only; immutable identity and association, mutable owner and queues under group lock.
 * RU: Нативная запись; неизменяемые ID и связь, владелец и очереди под lock группы. */
struct StandardSyncRecord
{
    GlobalNative kind;        /* Immutable class / Неизменяемый класс. */
    size_t index;             /* Published stable ID / Стабильный ID. */
    size_t mutex_id;          /* Associated mutex for condition / Связанный mutex. */
    size_t owner;             /* Worker ID or sentinel / ID владельца либо признак отсутствия. */
    unsigned int depth;       /* Recursive acquisition count / Глубина рекурсии. */
    StandardSyncQueue queue;  /* Mutex acquisition or condition wait / Очередь захвата либо ожидания. */
    StandardSyncRecord(GlobalNative type, size_t associated);
};


/* EN: Lookup an exact session facade under group lock; result stable until join.
 * RU: Найти точный локальный объект под lock; запись стабильна до join. */
StandardSyncRecord *standard_sync_record(StandardWorkers &session, FVM_Object *object);


/* [GC:] EN: Materialize a pinned facade by stable ID, checking active profile.
 * RU: Создать удерживаемый объект по ID, проверяя профиль вызывающего. */
FVM_Result standard_sync_facade(FVM_Context *context, StandardWorkers &session, size_t id, FVM_Value &out);


/* EN: Required public method metadata for the class and name.
 * RU: Метаданные метода класса по имени. */
size_t standard_sync_arity(GlobalNative id, const FVM_Value &key);


/* [GC:] EN: Read the condition's associated owner-local Mutex.
 * RU: Прочитать связанный локальный Mutex условия. */
FVM_Result read_standard_sync(FVM_Context *context, StandardWorkers &session, const FVM_Value &receiver, FVM_Value &out);


/* [GC:] EN: Execute a synchronization operation with cancellable native waits.
 * RU: Выполнить операцию синхронизации с отменяемым нативным ожиданием. */
FVM_Result call_standard_sync(FVM_Context *context, StandardWorkers &session, const FVM_Value &receiver,
    GlobalNative id, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);
}
#endif

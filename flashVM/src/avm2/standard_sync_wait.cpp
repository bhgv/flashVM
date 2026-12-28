/* Copyright (c) 2026 bhgv
 * [GC:] EN: Recursive FIFO mutex and condition waits, bounded and cancellable.
 * RU: Рекурсивный FIFO mutex и ожидания condition с пределами и отменой.
 */
#include "standard_sync.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "flashvm/standard.h"
#include "monotonic_port.h"
#include <climits>

namespace fvm_avm2
{

/* EN: Test whether id is queued, while holding the registry lock.
 * RU: Проверить наличие ID в очереди под lock реестра. */
bool StandardSyncQueue::contains(size_t id) const
{
    for (size_t i = 0; i < count; ++i)
    {
        if (ids[i] == id)
        {
            return true;
        }
    }
    return false;
}


/* EN: Append unique worker ID; one blocked guest operation per worker bounds the queue.
 * RU: Добавить уникальный ID; одна блокирующая операция на worker ограничивает очередь. */
void StandardSyncQueue::append(size_t id)
{
    if (count < StandardWorkerLimit && !contains(id))
    {
        ids[count++] = id;
    }
}


/* EN: Remove id, preserving the relative order of remaining waiters.
 * RU: Удалить ID с сохранением порядка оставшихся ожидающих. */
void StandardSyncQueue::remove(size_t id)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (ids[i] == id)
        {
            for (size_t j = i + 1; j < count; ++j)
            {
                ids[j - 1] = ids[j];
            }
            --count;
            return;
        }
    }
}


namespace
{

/* EN: Internal outcome, converted to guest error only outside the group lock.
 * RU: Внутренний результат, преобразуемый в ошибку гостя лишь вне lock. */
enum Outcome
{
    Acquired, /* Operation complete / Операция завершена. */
    Busy, /* Nonblocking attempt failed / Неблокирующий захват не удался. */
    NotOwner, /* Operation requires ownership / Требуется владение. */
    Overflow, /* Recursion count exhausted / Исчерпана глубина рекурсии. */
    Cancelled, /* Cooperative stop / Кооперативная остановка. */
    Deadline, /* Primordial execution limit / Лимит исполнения первичного. */
    Failed /* Native clock or wait failed / Ошибка часов либо ожидания. */
};


/* EN: Check cancellation of a queued worker, under registry lock.
 * RU: Проверить отмену ожидающего worker под lock реестра. */
bool cancelled(StandardWorkerGroup &group, size_t id)
{
    StandardWorkerRecord &worker = *group.records[id];
    return worker.stop_requested || standard_worker_phase(worker) == StandardTerminated;
}


/* EN: Remove stopped waiters without disturbing FIFO order.
 * RU: Удалить остановленных ожидающих, не нарушая FIFO. */
void prune(StandardWorkerGroup &group, StandardSyncQueue &queue)
{
    size_t i = 0;
    while (i < queue.count)
    {
        if (cancelled(group, queue.ids[i]))
        {
            queue.remove(queue.ids[i]);
        }
        else
        {
            ++i;
        }
    }
}


/* EN: Reclaim ownership only when owner has actually terminated, not on stop request.
 * RU: Освободить владение только после фактического завершения, не при запросе остановки. */
void refresh(StandardWorkerGroup &group, StandardSyncRecord &mutex)
{
    if (mutex.owner != StandardWorkerLimit &&
        standard_worker_phase(*group.records[mutex.owner]) == StandardTerminated)
    {
        mutex.owner = StandardWorkerLimit;
        mutex.depth = 0;
    }
    prune(group, mutex.queue);
}


/* EN: Per-operation clock for explicit timeout and primordial hard deadline.
 * RU: Часы операции для явного тайм-аута и жёсткого предела первичного worker. */
class Wait
{
    StandardWorkers &session_; /* Borrowed local binding / Локальная привязка. */
    double start_;             /* Monotonic origin in ms / Начало в мс. */
    bool valid_;               /* Clock initialized / Часы доступны. */

  public:
    /* EN: Capture monotonic origin for session.
     * RU: Зафиксировать монотонное время начала для сессии. */
    explicit Wait(StandardWorkers &session) : session_(session), start_(0), valid_(fvm_port_monotonic_ms(&start_)) {}

    /* EN: Check cancellation, elapsed milliseconds and hard limit while locked.
     * RU: Проверить отмену, истекшие мс и жёсткий предел под lock. */
    Outcome check(double &elapsed) const
    {
        if (cancelled(*session_.group, session_.current))
        {
            return Cancelled;
        }
        double now = start_;
        if (!valid_ || !fvm_port_monotonic_ms(&now))
        {
            return Failed;
        }
        elapsed = now - start_;
        return !session_.current && elapsed >= 15000.0 ? Deadline : Acquired;
    }

    /* EN: Atomically release group lock for short sleep; reacquire on return.
     * RU: Атомарно отпустить lock группы на короткое ожидание; затем захватить. */
    Outcome pause() const
    {
        return fvm_port_sync_wait_ms(session_.group->sync, 10UL) ? Acquired : Failed;
    }
};


/* EN: Acquire mutex in queue order, restoring depth for condition waits.
 * Requires group lock. On cancellation/failure remove this ID before returning.
 * RU: Захватить mutex в порядке очереди, восстановить глубину после condition.
 * Требуется lock группы; при отмене/ошибке удалить ID перед возвратом. */
Outcome acquire(StandardWorkers &session, StandardSyncRecord &mutex, Wait &wait, unsigned int depth)
{
    StandardWorkerGroup &group = *session.group;
    const size_t id = session.current;
    mutex.queue.append(id);
    Outcome result = Acquired;
    while (true)
    {
        double elapsed = 0;
        result = wait.check(elapsed);
        if (result != Acquired)
        {
            break;
        }
        refresh(group, mutex);
        if (mutex.owner == StandardWorkerLimit && mutex.queue.count && mutex.queue.ids[0] == id)
        {
            mutex.owner = id;
            mutex.depth = depth;
            break;
        }
        result = wait.pause();
        if (result != Acquired)
        {
            break;
        }
    }
    mutex.queue.remove(id);
    fvm_port_sync_signal_all(group.sync);
    return result;
}


/* EN: Lock, try or unlock for caller ID. The recursive path does not queue.
 * RU: Захватить, попробовать или отпустить для ID вызывающего; рекурсия вне очереди. */
Outcome mutex_operation(StandardWorkers &session, StandardSyncRecord &mutex, const FVM_Value &key)
{
    StandardWorkerGroup &group = *session.group;
    StandardWorkerLock lock(group);
    const size_t id = session.current;
    refresh(group, mutex);
    if (core_name(key, "unlock"))
    {
        if (mutex.owner != id)
        {
            return NotOwner;
        }
        if (!--mutex.depth)
        {
            mutex.owner = StandardWorkerLimit;
            fvm_port_sync_signal_all(group.sync);
        }
        return Acquired;
    }
    if (cancelled(group, id))
    {
        return Cancelled;
    }
    if (mutex.owner == id)
    {
        if (mutex.depth == UINT_MAX)
        {
            return Overflow;
        }
        ++mutex.depth;
        return Acquired;
    }
    if (mutex.owner == StandardWorkerLimit && !mutex.queue.count)
    {
        mutex.owner = id;
        mutex.depth = 1;
        return Acquired;
    }
    if (core_name(key, "tryLock"))
    {
        return Busy;
    }
    Wait wait(session);
    return acquire(session, mutex, wait, 1);
}


/* EN: Transfer one/all condition waiters into the mutex FIFO, or wait with timeout.
 * Normal exit reacquires all recursive levels; cancellation/deadline is abnormal.
 * RU: Перенести одного/всех ожидающих в FIFO mutex либо ожидать с тайм-аутом.
 * При нормальном выходе восстановить глубину; отмена/жёсткий предел — аварийный выход. */
Outcome condition_operation(StandardWorkers &session, StandardSyncRecord &condition, const FVM_Value &key,
    double timeout, bool &timed_out)
{
    StandardWorkerGroup &group = *session.group;
    StandardWorkerLock lock(group);
    StandardSyncRecord &mutex = *group.sync_records[condition.mutex_id];
    const size_t id = session.current;
    refresh(group, mutex);
    prune(group, condition.queue);
    if (mutex.owner != id)
    {
        return NotOwner;
    }
    if (!core_name(key, "wait"))
    {
        const bool all = core_name(key, "notifyAll");
        while (condition.queue.count)
        {
            const size_t w = condition.queue.ids[0];
            condition.queue.remove(w);
            mutex.queue.append(w);
            if (!all)
            {
                break;
            }
        }
        fvm_port_sync_signal_all(group.sync);
        return Acquired;
    }
    Wait wait(session);
    const unsigned int depth = mutex.depth;
    condition.queue.append(id);
    mutex.owner = StandardWorkerLimit;
    mutex.depth = 0;
    fvm_port_sync_signal_all(group.sync);
    Outcome result = Acquired;
    while (true)
    {
        double elapsed = 0;
        result = wait.check(elapsed);
        if (result != Acquired)
        {
            break;
        }
        if (!condition.queue.contains(id))
        {
            break;
        }
        if (timeout >= 0.0 && elapsed >= timeout)
        {
            timed_out = true;
            condition.queue.remove(id);
            mutex.queue.append(id);
            break;
        }
        result = wait.pause();
        if (result != Acquired)
        {
            break;
        }
    }
    if (result == Acquired)
    {
        result = acquire(session, mutex, wait, depth);
    }
    condition.queue.remove(id);
    mutex.queue.remove(id);
    fvm_port_sync_signal_all(group.sync);
    return result;
}
}


/* [GC:] EN: Validate receiver and timeout before locking; translate native outcome after unlock.
 * RU: Проверить получателя и тайм-аут до lock; преобразовать результат после unlock. */
FVM_Result call_standard_sync(FVM_Context *context, StandardWorkers &session, const FVM_Value &receiver,
    GlobalNative id, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out)
{
    StandardSyncRecord *record = standard_sync_record(session, receiver.object);
    if (!record || record->kind != id)
    {
        return raise_error(context, NativeIllegalOperationError, "Invalid synchronization receiver", 0);
    }
    double timeout = -1;
    if (count && id == NativeStandardCondition)
    {
        const FVM_Result status = fvm_value_to_number(context, &args[0], &timeout);
        if (status != FVM_OK)
        {
            return status;
        }
        if (timeout != -1.0 && !(timeout >= 0.0 && timeout <= 2147483647.0))
        {
            return raise_error(context, NativeArgumentError, "Invalid Condition timeout", 2004);
        }
    }
    bool timed_out = false;
    const Outcome result = id == NativeStandardMutex ? mutex_operation(session, *record, key) :
        condition_operation(session, *record, key, timeout, timed_out);
    fvm_value_undefined(&out);
    if (result == Acquired || result == Busy)
    {
        if (core_name(key, "tryLock") || core_name(key, "wait"))
        {
            fvm_value_boolean(&out, core_name(key, "wait") ? timed_out : result == Acquired);
        }
        return FVM_OK;
    }
    if (result == NotOwner || result == Overflow)
    {
        return raise_error(context, NativeIllegalOperationError,
            result == NotOwner ? "Caller does not own Mutex" : "Mutex recursion overflow", 0);
    }
    if (result == Deadline)
    {
        return raise_error(context, NativeScriptTimeoutError, "Primordial synchronization wait timed out", 1502);
    }
    return FVM_ERROR;
}
}

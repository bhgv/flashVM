/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share the owner-local scheduler's admission and cancellation between runtimes.
 * RU: Общие правила регистрации и отмены вызовов для обеих VM в потоке владельца.
 */
#ifndef FVM_STANDARD_TIMER_SCHEDULE_HPP
#define FVM_STANDARD_TIMER_SCHEDULE_HPP
#include "../core/runtime.hpp"

class FVM_ExecutionWorkScope; /* Shared budget for copying retained values and editing the queue. */


/* EN: Check whether context permits scheduler access on its owner thread.
 * RU: Проверить, разрешён ли доступ к планировщику в потоке владельца context. */
inline bool fvm_timer_owner(const FVM_Context *context)
{
    return context && !context->destroying && !context->gc_collecting && !context->gc_releasing;
}


/* EN: The second retained slot is an optional dispatch tag for non-method
 * AS3 lease calls: Boolean true, instead of undefined. No public argument
 * occupies this slot. Legacy AVM1 callbacks and posts keep undefined.
 * RU: Второй удерживаемый слот — метка вызова lease из AS3 без метода:
 * Boolean true вместо undefined. Это не аргумент пользователя; AVM1
 * и posts сохраняют undefined. */
bool fvm_timer_is_avm2_lease(const FVM_ScheduledCall &record);


/* EN: Check a tagged lease for revocation without calling extension code.
 * RU: Проверить отзыв помеченного lease без вызова кода расширения. */
bool fvm_timer_revoked_lease(const FVM_ScheduledCall &record);


/* [GC:] EN: Copy value into the caller-rooted record under work, retaining strings on success.
 * RU: Скопировать value в удерживаемую запись record с бюджетом work и сохранить строки. */
FVM_Result fvm_timer_snapshot(FVM_Context *context, FVM_ScheduledCall &record, const FVM_Value &value,
                             FVM_ExecutionWorkScope &work);


/* [GC:] EN: Publish a complete rooted record with a never-reused id. On error
 * leave id and the scheduler unchanged. May throw std::bad_alloc.
 * RU: Опубликовать готовую удерживаемую запись с уникальным id. При ошибке
 * оставить id и очередь прежними. Возможен std::bad_alloc. */
FVM_Result fvm_timer_publish(FVM_Context *context, FVM_ScheduledCall &record, FVM_ExecutionWorkScope &work,
                             unsigned long &id);


/* EN: Borrow the owner's still-pending record for id until the next queue edit.
 * RU: Заимствовать запись владельца с id до следующего изменения очереди. */
FVM_ScheduledCall *fvm_timer_pending(FVM_Context *context, unsigned long id);


/* EN: Cancel id after charging queue work. A missing id succeeds unchanged.
 * RU: Отменить id после учёта работы с очередью. Отсутствующий id допустим. */
FVM_Result fvm_timer_cancel(FVM_Context *context, unsigned long id, FVM_ExecutionWorkScope &work);


/* EN: Reset a live timed record's deadline using delay in monotonic milliseconds.
 * On clock failure its old deadline survives. The owner retains the record.
 * RU: Пересчитать срок записи с задержкой delay в монотонных миллисекундах.
 * При ошибке часов сохранить прежний срок. Владелец удерживает запись. */
FVM_Result fvm_timer_restart(FVM_Context *context, FVM_ScheduledCall &record, double delay);
#endif

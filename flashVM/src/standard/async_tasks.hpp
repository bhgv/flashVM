/* Copyright (c) 2026 bhgv
 * EN: Internal script entry and cleanup for detached OS-thread tasks.
 * RU: Внутренний запуск и очистка задач в отдельных системных потоках.
 */
#ifndef FVM_STANDARD_ASYNC_TASKS_HPP
#define FVM_STANDARD_ASYNC_TASKS_HPP /* Guard private declarations. */

#include "flashvm/value.h"


/* EN: Run args[0] on an independent OS thread. Return a task in out.
 * RU: Запустить args[0] в отдельном системном потоке. Вернуть задачу в out. */
FVM_Result fvm_builtin_async_run(FVM_Context *context, FVM_Object *self, unsigned count,
                                const FVM_Value *args, FVM_Value *out, void *unused);


/* [GC:] EN: Capture args[0] for invocation from a compiled worker entry.
 * RU: Захватить args[0] для вызова из входа рабочей функции. */
FVM_Result fvm_builtin_async_wrap(FVM_Context *context, FVM_Object *self, unsigned count,
                                 const FVM_Value *args, FVM_Value *out, void *unused);
/* EN: Wait for an owner publication inside a capturing worker. No owner-loop wait.
 * RU: Дождаться публикации владельца в потоке с захватами. Поток владельца не ждёт. */
FVM_Result fvm_builtin_async_wait(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);
FVM_Result fvm_builtin_async_block(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);
FVM_Result fvm_builtin_async_call(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);
FVM_Result fvm_builtin_async_observe(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);
void fvm_async_observers_cleanup(FVM_Context *);

/* [GC:] EN: Exchange capture publications at one owner boundary.
 * RU: Обменяться публикациями захватов на одной границе владельца. */
FVM_Result fvm_async_tasks_exchange(FVM_Context *, bool receive);


/* [GC:] EN: Reclaim released tasks on the owner. Join unfinished ones only at teardown.
 * RU: Освободить снятые задачи у владельца. Ждать незавершённые только при закрытии. */
unsigned fvm_async_tasks_reap(FVM_Context *context, bool teardown);


/* EN: Stop workers of unloaded AVM2 movies, including detached descendants.
 * RU: Остановить потоки выгруженных фильмов AVM2, включая их потомков. */
void fvm_async_cancel_retired_movies(FVM_Context *context);
#endif

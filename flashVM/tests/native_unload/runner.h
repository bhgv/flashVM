/* Copyright (c) 2026 bhgv
 * [GC:] EN: Private entry points shared by the test host and worker drivers.
 * RU: Закрытые точки входа хоста проверки и рабочих потоков.
 */
#ifndef FVM_NATIVE_UNLOAD_RUNNER_H
#define FVM_NATIVE_UNLOAD_RUNNER_H /* Test guard / Защита теста. */
#include "contract.h"
#include "flashvm/execution_mode.h"


/* [GC:] EN: In context's owner thread call the stored function using mode.
 * Borrow state for counters. Return true on the expected live or revoked result.
 * RU: В потоке владельца context вызвать сохранённую функцию в режиме mode.
 * Заимствовать state для счётчиков. Вернуть истину при ожидаемом результате с учётом отзыва. */
int native_unload_execute(FVM_Context *context, Fixture *state, FVM_ExecutionMode mode, int revoked);


/* [GC:] EN: Borrow module and the active owner registration through all joins.
 * Return true if the independent worker calls, cancellation and ownership checks pass.
 * RU: Заимствовать module и регистрацию владельца до завершения всех потоков.
 * Вернуть истину при успехе независимых вызовов, отмены и проверок владельца. */
int native_unload_workers(FVM_Context *owner, const Module *module, const Fixture *active);

#endif

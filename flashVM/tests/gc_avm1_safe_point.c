/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify automatic progress through AVM1 and JIT instruction polls.
 * RU: Проверить автоматический GC в безопасных точках AVM1 и JIT.
 */
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/value.h"
#include "../ports/thread_port.h"
#include "../src/gc/background/background.h"
#include <stdio.h>
#include <stdlib.h>


/* [GC:] EN: Run the same rooted checkpoint in mode using a fresh runtime.
 * RU: Выполнить одинаковую безопасную точку mode в новой среде. */
static int exercise(FVM_ExecutionMode mode)
{
    static const unsigned char end_action[] = {0}; /* One rooted AVM1 instruction boundary. */
    FVM_Config config;
    FVM_Runtime *runtime;
    FVM_Context *context;
    FVM_Object *object;
    FVM_GCBackgroundStats stats;
    unsigned long count = 0, pending = 0;
    unsigned int turn;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK || fvm_gc_mode(context, 100) != FVM_OK ||
        fvm_execution_set_mode(context, mode, 0) != FVM_OK)
    {
        return 0;
    }
    for (turn = 0; turn < 105; ++turn)
    {
        if (fvm_object_create(context, &object) != FVM_OK)
        {
            return 0;
        }
    }
    if (fvm_gc_pending_allocations(context, &pending) != FVM_OK || pending < 100 ||
        fvm_avm1_execute(context, end_action, sizeof(end_action)) != FVM_OK)
    {
        return 0;
    }
    fvm_gc_background_stats(context, &stats);
    /* [GC:] EN: Submission uses try-lock; worker startup can briefly hold
     * the queue. Retry only until admitted, not until the result is accepted.
     * RU: Отправка неблокирующая; запуск потока может занять очередь.
     * Повторять до отправки, не до принятия результата. */
    for (turn = 0; turn < 3000 && stats.pending && !stats.submitted; ++turn)
    {
        fvm_port_thread_sleep_us(1000);
        if (fvm_avm1_execute(context, end_action, sizeof(end_action)) != FVM_OK)
        {
            return 0;
        }
        fvm_gc_background_stats(context, &stats);
    }
    if (stats.submitted != 1 || stats.completed || stats.workers != 2 || !stats.pending ||
        fvm_gc_object_count(context, &count) != FVM_OK || count != 106)
    {
        fputs("the instruction checkpoint did not schedule an independent trace\n", stderr);
        return 0;
    }
    for (turn = 0; turn < 3000 && stats.released < 105; ++turn)
    {
        fvm_port_thread_sleep_us(1000);
        if (fvm_avm1_execute(context, end_action, sizeof(end_action)) != FVM_OK)
        {
            return 0;
        }
        fvm_gc_background_stats(context, &stats);
    }
    if (stats.completed != 1 || stats.detached != 105 || stats.released != 105 || stats.pending ||
        fvm_gc_object_count(context, &count) != FVM_OK || count != 1 ||
        fvm_gc_pending_allocations(context, &pending) != FVM_OK || pending)
    {
        fputs("automatic GC did not commit and free the unreachable heap\n", stderr);
        return 0;
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return 1;
}


/* [GC:] EN: Run both entry modes with independent worker statistics.
 * RU: Проверить оба режима с независимой статистикой потоков. */
int main(void)
{
    return exercise(FVM_EXECUTION_INTERPRETER) && exercise(FVM_EXECUTION_JIT) ? EXIT_SUCCESS : EXIT_FAILURE;
}

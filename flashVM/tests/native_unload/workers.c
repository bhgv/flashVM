/* Copyright (c) 2026 bhgv
 * [GC:] EN: One trusted loaded module, independent FlashVM workers, no shared VM objects.
 * RU: Один доверенный модуль и независимые рабочие потоки без общих объектов VM.
 */
#include "runner.h"
#include "flashvm/jit.h"
#include "flashvm/worker.h"
#include <stdio.h>
#include <string.h>

#define LIVE_WORKERS 2U /* Parallel callers / Параллельные вызовы. */
#define TOTAL_WORKERS (LIVE_WORKERS + 1U) /* Last is cancelled / Последний отменён. */


/* [GC:] EN: Only the assigned worker mutates state until join. No context pointers here.
 * RU: До завершения state меняет только назначенный поток. Указателей на контекст нет. */
typedef struct Task
{
    Fixture state;        /* Private callbacks / Собственные обработчики. */
    const Module *module; /* Held by host through join / Удерживается хостом до join. */
} Task;


/* [GC:] EN: Use a host token solely for the negative lookup in the worker context.
 * Retain a wrapper via a global. Return false on rollback, dispatch or GC failure.
 * RU: Проверить чужой номер хоста в контексте потока. Оставить ссылку в глобальной
 * переменной. Вернуть ложь при сбое отката, вызова или сборки мусора. */
static int check_worker(FVM_Context *context, Task *task, FVM_NativeLease foreign)
{
    Fixture *local = &task->state;
    FVM_NativeApiV1 *api = &local->api.v2.v1;
    FVM_Value saved;
    FVM_NativeLease mixed[2];
    if (task->module->install(context, local) != FVM_OK)
    {
        return 0;
    }
    mixed[0] = local->tokens[1];
    mixed[1] = foreign;
    if (local->api.lease_revoke_many(context, mixed, 2) != FVM_NOT_FOUND ||
        api->get_global_bytes(context, "second", 6, &saved) != FVM_OK || saved.type != FVM_VALUE_OBJECT ||
        api->set_global_bytes(context, "stored", 6, &saved) != FVM_OK ||
        !native_unload_execute(context, local, FVM_EXECUTION_INTERPRETER, 0) ||
        (fvm_jit_available() && !native_unload_execute(context, local, FVM_EXECUTION_JIT, 0)) ||
        local->api.lease_revoke_many(context, local->tokens, 2) != FVM_OK || fvm_gc_collect(context, NULL) != FVM_OK)
    {
        return 0;
    }
    return native_unload_execute(context, local, FVM_EXECUTION_INTERPRETER, 1) &&
        (!fvm_jit_available() || native_unload_execute(context, local, FVM_EXECUTION_JIT, 1));
}


/* [GC:] EN: On the worker thread, consume the copied input number. Borrow userdata
 * through context teardown. Report the local call count in output or return an error.
 * RU: В рабочем потоке получить копию числа input. Данные userdata живут до уничтожения
 * контекста. Вернуть число вызовов в output либо сообщить об ошибке. */
static FVM_Result run(FVM_Context *context, const FVM_Value *input, FVM_Value *output, void *userdata)
{
    Task *task = (Task *)userdata;
    FVM_Worker *current = NULL;
    int stopped = 0;
    if (input->type != FVM_VALUE_NUMBER || fvm_worker_current(context, &current) != FVM_OK ||
        fvm_worker_stop_requested(current, &stopped) != FVM_OK)
    {
        return FVM_ERROR;
    }
    if (!stopped && !check_worker(context, task, (FVM_NativeLease)input->number))
    {
        return FVM_ERROR;
    }
    task->state.api.v2.v1.value_number(output, task->state.calls);
    return FVM_OK;
}


/* [GC:] EN/RU: See runner.h / См. runner.h. */
int native_unload_workers(FVM_Context *owner, const Module *module, const Fixture *active)
{
    Task tasks[TOTAL_WORKERS];
    FVM_Worker *workers[TOTAL_WORKERS];
    FVM_Value input;
    FVM_Config config;
    unsigned int created = 0;
    unsigned int i;
    int ok = 1;
    memset(tasks, 0, sizeof(tasks));
    if (fvm_config_init(&config) != FVM_OK)
    {
        return 0;
    }
    active->api.v2.v1.value_number(&input, (double)active->tokens[0]);
    for (i = 0; i < TOTAL_WORKERS; ++i)
    {
        tasks[i].state.api = active->api;
        tasks[i].module = module;
        if (fvm_worker_run_suspended(&config, run, &input, tasks + i, workers + i) != FVM_OK)
        {
            ok = 0;
            break;
        }
        ++created;
    }
    for (i = 0; i < created; ++i)
    {
        if ((ok && i < LIVE_WORKERS ? fvm_worker_start(workers[i]) : fvm_worker_stop(workers[i])) != FVM_OK)
        {
            ok = 0;
        }
    }
    /* EN: Always drain every launched thread, including on partial failure.
     * RU: Даже при частичной ошибке дождаться всех запущенных потоков. */
    for (i = 0; i < created; ++i)
    {
        FVM_Value output;
        const Fixture *local = &tasks[i].state;
        const unsigned int expected = i < LIVE_WORKERS ? (fvm_jit_available() ? 2U : 1U) : 0U;
        if (fvm_worker_join(workers[i], &output) != FVM_OK || output.type != FVM_VALUE_NUMBER ||
            output.number != expected || local->calls != expected ||
            (i < LIVE_WORKERS && active->api.lease_revoke_many(owner, local->tokens, 2) != FVM_NOT_FOUND) ||
            (i == LIVE_WORKERS && (local->tokens[0] || local->tokens[1])))
        {
            fprintf(stderr, "native worker %u failed\n", i);
            ok = 0;
        }
        fvm_worker_destroy(workers[i]);
    }
    return ok;
}

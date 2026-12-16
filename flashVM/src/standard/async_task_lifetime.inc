/* Copyright (c) 2026 bhgv
 * EN: Retire native workers without keeping completed script handles in the active list.
 * RU: Завершать нативные потоки, оставляя готовые обёртки вне списка активных задач.
 */


/* EN: Check both native execution and owner-side result initialization.
 * RU: Проверить исполнение потока и инициализацию результата у владельца. */
static bool worker_running(const FVM_AsyncTask *task)
{
    FVM_WorkerState state;
    return task->restoring_result || (task->worker && fvm_worker_state(task->worker, &state) == FVM_OK &&
        state != FVM_WORKER_FINISHED);
}


/* EN: Request stop and wake a lexical wait without joining. An already collected
 * worker has no action left to cancel.
 * RU: Запросить остановку и разбудить ожидание захвата без join.
 * Задача после сбора потока уже не требует отмены. */
static FVM_Result stop_task(FVM_AsyncTask *task)
{
    if (!task->worker)
    {
        return FVM_OK;
    }
    FVM_Result status = fvm_worker_stop(task->worker);
    fvm_async_capture_cancel(task->setup.capture);
    return status;
}


/* EN/RU: See async_tasks.hpp. / См. async_tasks.hpp. */
void fvm_async_cancel_retired_movies(FVM_Context *context)
{
    for (FVM_AsyncTask *task = context->async_tasks; task; task = task->next)
    {
        if (task->worker && !task->released && task->handle->resource_kind == FVM_RESOURCE_AVM2_ASYNC_TASK &&
            !fvm_avm2::loader_scope_active(task->handle->resource_result.object))
        {
            stop_task(task);
        }
    }
}


/* EN: Request cooperative cancellation of this task without blocking its caller.
 * RU: Запросить кооперативную остановку задачи без блокировки вызывающего. */
static FVM_Result cancel_task(FVM_Context *, FVM_Object *, unsigned count,
                              const FVM_Value *, FVM_Value *out, void *userdata)
{
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_AsyncTask *task = static_cast<FVM_AsyncTask *>(userdata);
    fvm_value_undefined(out);
    return stop_task(task);
}


/* EN: Release launch inputs and diagnostics when no worker can use them.
 * RU: Освободить входные данные и диагностику, когда поток уже их не использует. */
static void release_worker_setup(FVM_AsyncWorkerSetup &setup)
{
    fvm_worker_input_free(setup.input_holds);
    setup.input_holds = 0;
    fvm_debug_release_sources(setup.fault_sources);
    setup.fault_sources = 0;
    if (setup.release_program)
    {
        setup.release_program(setup.program);
        setup.program = 0;
        setup.release_program = 0;
    }
}


/* EN: Join and transfer the final result before freeing the detached program.
 * RU: Дождаться выхода потока и перенести результат перед освобождением программы. */
static void collect_worker(FVM_AsyncTask *task)
{
    if (task->worker)
    {
        fvm_worker_join(task->worker, 0);
        task->output_status = fvm_worker_take_output(task->worker, &task->output);
        fvm_worker_destroy(task->worker);
        task->worker = 0;
        release_worker_setup(task->setup);
        if (!task->released && !task->object_result && task->handle->resource_kind == FVM_RESOURCE_AVM2_ASYNC_TASK)
        {
            fvm_avm2::release_worker_domains(*task->handle);
        }
    }
}


/* [GC:] EN: Keep the task on the owner list while it has worker or delivery work.
 * RU: Держать задачу в списке владельца до завершения потока или доставки. */
static void link_task(FVM_Context *context, FVM_AsyncTask *task)
{
    task->next = context->async_tasks;
    task->linked = true;
    context->async_tasks = task;
}


/* [GC:] EN: Remove the task from the owner list and release any reached-block pin.
 * RU: Удалить задачу из списка владельца и снять корень запущенного блока. */
static void unlink_task(FVM_Context *context, FVM_AsyncTask **link)
{
    FVM_AsyncTask *task = *link;
    *link = task->next;
    task->next = 0;
    task->linked = false;
    if (task->retained)
    {
        fvm_gc_unpin(context, task->retained);
        task->retained = 0;
    }
}


/* [GC:] EN: Destroy an unlinked native record with its detached result.
 * RU: Освободить снятую нативную запись вместе с отделённым результатом. */
static void destroy_task(FVM_AsyncTask *task)
{
    fvm_worker_value_free(task->object_result);
    if (task->output.type == FVM_VALUE_STRING)
    {
        std::free(const_cast<char *>(task->output.string));
    }
    delete task;
}


/* [GC:] EN: The wrapper releases a detached record directly. A listed task
 * remains owned by the owner loop until cancellation and retirement settle.
 * RU: Обёртка освобождает отделённую запись сразу. Задача из списка сохраняется
 * у владельца до завершения отмены и освобождения потока. */
static void release_task(void *userdata)
{
    FVM_AsyncTask *task = static_cast<FVM_AsyncTask *>(userdata);
    if (task->linked)
    {
        task->released = true;
        stop_task(task);
    }
    else
    {
        destroy_task(task);
    }
}


/* [GC:] EN: Reap finished native workers and reclaim dropped handles. During
 * teardown the wrapper finalizers have already requested stop; join them all.
 * RU: Освободить завершившиеся потоки и снятые обёртки. При закрытии
 * финализаторы уже запросили остановку; дождаться выхода всех потоков. */
unsigned fvm_async_tasks_reap(FVM_Context *context, bool teardown)
{
    unsigned running = 0;
    FVM_AsyncTask **link = &context->async_tasks;
    while (*link)
    {
        FVM_AsyncTask *task = *link;
        if (!teardown && worker_running(task))
        {
            ++running;
        }
        else
        {
            collect_worker(task);
            if (task->released)
            {
                fvm_async_capture_destroy(context, task->setup.capture);
                unlink_task(context, link);
                destroy_task(task);
                continue;
            }
        }
        link = &task->next;
    }
    return running;
}

/* Copyright (c) 2026 bhgv
 * EN: Own script-visible handles to detached AVM1 workers in the launching context.
 * RU: Хранить объекты задач отделённых потоков AVM1 в контексте запуска.
 */
#include "async_tasks.hpp"
#include "async_capture.hpp"
#include "../core/runtime.hpp"
#include "../core/worker_context.h"
#include "flashvm/async.h"
#include "../avm1/action_codes.h"
#include "../avm1/handlers/support.hpp"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "flashvm/userdata.h"
#include "flashvm/worker.h"
#include <new>


/* [GC:] EN: Native record shared by the wrapper and the owner reaper, never by worker code.
 * RU: Нативная запись обёртки и очистки владельца, недоступная коду рабочего потока. */
struct FVM_AsyncTask
{
    FVM_AsyncWorkerSetup setup; /* Immutable native setup, borrowed by the worker until join. */
    FVM_Worker *worker;   /* Owned join handle after launch. */
    FVM_AsyncTask *next;  /* Next record in the launching context. */
    FVM_Object *handle;   /* Borrowed wrapper while its userdata is still alive. */
    FVM_Object *retained; /* Reached block retained through completion. */
    FVM_Result exchange_status; /* First publication failure, reported by poll. */
    unsigned long id;   /* Owner-local publication writer identity. */
    bool released;      /* Wrapper was collected and no method can use this record. */
};


static FVM_Result post_completion(FVM_Context *, FVM_AsyncTask *);


/* EN: Stop the worker and wake a lexical wait without joining it.
 * RU: Запросить остановку и разбудить ожидание захвата без join. */
static FVM_Result stop_task(FVM_AsyncTask *task)
{
    FVM_Result status = fvm_worker_stop(task->worker);
    fvm_async_capture_cancel(task->setup.capture);
    return status;
}


/* [GC:] EN: Request cooperative stop without waiting from GC. Free unlaunched records directly.
 * RU: Запросить кооперативную отмену без ожидания в GC. Запись без потока освободить сразу. */
static void release_task(void *userdata)
{
    FVM_AsyncTask *task = static_cast<FVM_AsyncTask *>(userdata);
    if (task->worker)
    {
        task->released = true;
        stop_task(task);
    }
    else
    {
        delete task;
    }
}


/* [GC:] EN: Consume released handles once. Return the number of workers still executing.
 * RU: Однократно снять освобождённые потоки и вернуть число работающих потоков. */
unsigned fvm_async_tasks_reap(FVM_Context *context, bool teardown)
{
    unsigned running = 0;
    FVM_AsyncTask **link = &context->async_tasks;
    while (*link)
    {
        FVM_AsyncTask *task = *link;
        FVM_WorkerState state;
        fvm_worker_state(task->worker, &state);
        if (task->retained && (teardown || (state == FVM_WORKER_FINISHED && !task->setup.capture)))
        {
            fvm_gc_unpin(context, task->retained);
            task->retained = 0;
        }
        if (task->released && (teardown || state == FVM_WORKER_FINISHED))
        {
            fvm_worker_join(task->worker, 0);
            fvm_worker_destroy(task->worker);
            fvm_async_capture_destroy(context, task->setup.capture);
            *link = task->next;
            delete task;
        }
        else
        {
            link = &task->next;
            if (state != FVM_WORKER_FINISHED)
            {
                ++running;
            }
        }
    }
    return running;
}


/* [GC:] EN: Publish from the launching context and keep a failure local to its task.
 * RU: Публиковать из контекста запуска и оставлять ошибку в её задаче. */
FVM_Result fvm_async_tasks_exchange(FVM_Context *context, bool receive)
{
    if (context->async_exchanging || !context->async_tasks)
    {
        return FVM_OK;
    }
    context->async_exchanging = true;
    FVM_Result status = FVM_OK;
    for (FVM_AsyncTask *task = context->async_tasks; task && status == FVM_OK; task = task->next)
    {
        if (task->released || (!receive && !task->setup.capture))
        {
            continue;
        }
        /* [GC:] Capture deserialization can collect wrappers. A finalizer must
         * not cancel this same capture under its exchange lock. */
        status = fvm_gc_pin(context, task->handle);
        if (status != FVM_OK)
        {
            break;
        }
        FVM_WorkerState state;
        fvm_worker_state(task->worker, &state);
        if (task->setup.capture)
        {
            if (task->exchange_status == FVM_OK)
            {
                task->exchange_status = fvm_async_capture_owner(context, task->setup.capture, receive, task->id);
                if (task->exchange_status != FVM_OK)
                {
                    stop_task(task);
                }
            }
            if (receive && state == FVM_WORKER_FINISHED)
            {
                fvm_async_capture_destroy(context, task->setup.capture);
                task->setup.capture = 0;
            }
        }
        if (receive && state == FVM_WORKER_FINISHED)
        {
            status = post_completion(context, task);
        }
        fvm_gc_unpin(context, task->handle);
    }
    context->async_exchanging = false;
    return status;
}


/* [GC:] EN: Copy one status snapshot into an owner-heap object in out. No wait or callback.
 * RU: Скопировать снимок состояния в объект кучи владельца в out. Без ожидания и колбэков. */
static FVM_Result poll_task(FVM_Context *context, FVM_Object *, unsigned count,
                            const FVM_Value *, FVM_Value *out, void *userdata)
{
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_AsyncTask *task = static_cast<FVM_AsyncTask *>(userdata);
    FVM_WorkerState state;
    fvm_worker_state(task->worker, &state);
    const bool done = state == FVM_WORKER_FINISHED;
    FVM_Value result;
    fvm_value_undefined(&result);
    FVM_Result completed = task->exchange_status != FVM_OK ? task->exchange_status :
        done ? fvm_worker_result(task->worker, &result) : FVM_NOT_FOUND;
    if (completed != FVM_OK)
    {
        fvm_value_undefined(&result);
    }
    FVM_Object *snapshot = 0;
    FVM_Result status = fvm_object_create(context, &snapshot);
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_gc_pin(context, snapshot);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value field;
    fvm_value_boolean(&field, done);
    status = fvm_object_set(context, snapshot, "done", &field);
    if (status == FVM_OK)
    {
        fvm_value_number(&field, completed);
        status = fvm_object_set(context, snapshot, "status", &field);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_set(context, snapshot, "value", &result);
    }
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = snapshot;
    }
    fvm_gc_unpin(context, snapshot);
    return status;
}


#include "async_task_completion.inc"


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


/* EN/RU: See async_worker.h. / См. async_worker.h. */
extern "C" void fvm_async_worker_setup(FVM_Context *owner, const FVM_AsyncWorkerSetup *setup)
{
    owner->async_setup = *setup;
    owner->async_setup.capture = 0;
}


/* [GC:] EN: Start a detached entry with borrowed arguments and return the owner task handle.
 * RU: Запустить отделённую функцию с переданными аргументами и вернуть задачу владельца. */
static FVM_Result start_task(FVM_Context *context, FVM_Object *function, unsigned count,
                             const FVM_Value *args, FVM_Value *out, FVM_Object *binding, bool retain)
{
    if (!context || !out || !function || count > FVM_WORKER_FUNCTION_INPUTS ||
        context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (fvm_async_tasks_reap(context, false) >= FVM_ASYNC_MAX_TASKS)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_ExecutionRoots roots(context, 1);
    FVM_Object *wrapper = 0;
    FVM_Result status = fvm_object_create(context, &wrapper);
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_gc_pin(context, wrapper);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_AsyncTask *task = new (std::nothrow) FVM_AsyncTask();
    if (!task)
    {
        fvm_gc_unpin(context, wrapper);
        return FVM_OUT_OF_MEMORY;
    }
    status = fvm_userdata_attach(context, wrapper, task, release_task);
    if (status != FVM_OK)
    {
        delete task;
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, wrapper, "poll", poll_task, task, wrapper);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, wrapper, "cancel", cancel_task, task, wrapper);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, wrapper, "onDone", on_done, task, wrapper);
    }
    if (status == FVM_OK)
    {
        FVM_Config config = context->runtime->config;
        config.userdata = 0;
        task->setup = context->async_setup;
        task->setup.mode = context->execution_mode.mode;
        FVM_Object *descriptor = binding ? function->resource_result.object : 0;
        if (descriptor)
        {
            status = fvm_async_capture_from_binding(context, binding, &task->setup.capture, &roots.values[0]);
            if (status == FVM_OK && task->setup.capture)
            {
                fvm_async_capture_notify(task->setup.capture, task->setup.notify, task->setup.state);
                status = fvm_object_set(context, descriptor, "closure", &roots.values[0]);
            }
        }
        if (status == FVM_OK)
        {
            status = fvm_worker_run_prepared(context, &config, function, count, args, &task->setup, &task->worker);
        }
        if (descriptor && task->setup.capture)
        {
            descriptor->properties.erase("closure");
        }
        if (status != FVM_OK)
        {
            fvm_async_capture_destroy(context, task->setup.capture);
            task->setup.capture = 0;
        }
    }
    if (status == FVM_OK)
    {
        task->handle = wrapper;
        if (task->setup.notify)
        {
            fvm_worker_notify_completion(task->worker, task->setup.notify, task->setup.state);
        }
        task->next = context->async_tasks;
        task->id = ++context->async_task_id;
        task->exchange_status = FVM_OK;
        task->retained = retain ? wrapper : 0;
        context->async_tasks = task;
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = wrapper;
    }
    if (status != FVM_OK || !retain)
    {
        fvm_gc_unpin(context, wrapper);
    }
    return status;
}


/* [GC:] EN: Interpret the first argument as an entry and snapshot the remaining values.
 * RU: Взять функцию из первого аргумента и скопировать остальные значения. */
FVM_Result fvm_builtin_async_run(FVM_Context *context, FVM_Object *, unsigned count,
                                const FVM_Value *args, FVM_Value *out, void *)
{
    if (!count || !args || args[0].type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return start_task(context, args[0].object, count - 1, args + 1, out, 0, false);
}


/* [GC:] EN: Launch the template with exactly its declared argument count.
 * RU: Запустить шаблон с точным числом объявленных аргументов. */
static FVM_Result call_detached(FVM_Context *context, FVM_Object *, unsigned count,
                                 const FVM_Value *args, FVM_Value *out, void *userdata)
{
    FVM_Object *binding = static_cast<FVM_Object *>(userdata);
    FVM_Value entry;
    FVM_Result status = fvm_object_get(context, binding, "entry", &entry);
    if (status != FVM_OK || entry.type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *function = entry.object;
    FVM_Value parameters, length;
    status = fvm_object_get(context, function->resource_result.object, "parameters", &parameters);
    if (status == FVM_OK && parameters.type == FVM_VALUE_OBJECT)
    {
        status = fvm_object_get(context, parameters.object, "length", &length);
    }
    if (status != FVM_OK || parameters.type != FVM_VALUE_OBJECT ||
        length.type != FVM_VALUE_NUMBER || length.number != count)
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    return start_task(context, function, count, args, out, binding, false);
}


/* [GC:] EN: Copy the code, formals and constant pool of a compiler-supplied
 * DefineFunction to a template without a caller timeline or lexical scope.
 * RU: Скопировать код, параметры и константы функции компилятора в шаблон
 * без шкалы времени и лексического окружения вызывающего фильма. */
static FVM_Result prepare_entry(FVM_Context *context, unsigned count, const FVM_Value *args,
                                FVM_Value *out, bool block)
{
    if (!args || (count != 1 && count != 2) || args[0].type != FVM_VALUE_OBJECT || !args[0].object ||
        (count == 2 && args[1].type != FVM_VALUE_STRING))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *function = args[0].object;
    if (function->resource_kind != FVM_RESOURCE_SCRIPT_FUNCTION ||
        function->script_body.callback || !function->resource_result_valid ||
        function->resource_result.type != FVM_VALUE_OBJECT)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value length;
    FVM_Result status = fvm_object_get(context, function, "length", &length);
    if (status != FVM_OK || length.type != FVM_VALUE_NUMBER ||
        !(length.number >= 0 && length.number <= FVM_WORKER_FUNCTION_INPUTS))
    {
        return status == FVM_OK ? FVM_UNSUPPORTED : status;
    }

    FVM_Object *source = function->resource_result.object;
    int function2 = 0;
    status = fvm_object_has_own(context, source, "function2", &function2);
    if (status != FVM_OK || function2)
    {
        return status == FVM_OK ? FVM_UNSUPPORTED : status;
    }

    const unsigned char empty_body[] = {FVM_AVM1_ACTION_END};
    FVM_Object *detached = 0;
    status = fvm_function_create_avm1(context, empty_body, sizeof(empty_body), 0, 0, 0, &detached);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ExecutionRoots roots(context, 2);
    roots.values[0].type = FVM_VALUE_OBJECT;
    roots.values[0].object = detached;
    FVM_Object *target = detached->resource_result.object;
    static const char *const fields[] = {"code", "constants", "parameters"};
    for (unsigned i = 0; status == FVM_OK && i < sizeof(fields) / sizeof(*fields); ++i)
    {
        FVM_Value field;
        status = fvm_object_get(context, source, fields[i], &field);
        if (status == FVM_OK)
        {
            status = fvm_object_set(context, target, fields[i], &field);
        }
    }
    if (status == FVM_OK)
    {
        FVM_Value no_timeline;
        fvm_value_undefined(&no_timeline);
        no_timeline.type = FVM_VALUE_NULL;
        status = fvm_object_set(context, target, "base_clip", &no_timeline);
    }
    if (status == FVM_OK)
    {
        status = fvm_async_capture_binding(context, function, detached, count == 2 ? args + 1 : 0,
            &roots.values[1]);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Object *binding = roots.values[1].object;
    if (block)
    {
        return start_task(context, detached, 0, 0, out, binding, true);
    }
    FVM_Object *wrapper = 0;
    status = fvm_function_create_native(context, call_detached, binding, binding, &wrapper);
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = wrapper;
    }
    return status;
}


FVM_Result fvm_builtin_async_wrap(FVM_Context *context, FVM_Object *, unsigned count,
                                 const FVM_Value *args, FVM_Value *out, void *)
{
    return prepare_entry(context, count, args, out, false);
}


FVM_Result fvm_builtin_async_block(FVM_Context *context, FVM_Object *, unsigned count,
                                  const FVM_Value *args, FVM_Value *out, void *)
{
    return prepare_entry(context, count, args, out, true);
}

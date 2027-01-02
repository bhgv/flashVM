/* Copyright (c) 2027 bhgv
 * EN: Exercise real worker stops, Watch handoff, stepping and direct cancellation.
 * RU: Проверить настоящие остановки, передачу Watch, шаг и прямую отмену worker.
 */
#include "../src/core/debug_tasks.h"
#include "../src/core/debug_watch_mailbox.hpp"
#include "../ports/channel_sync.h"
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "flashvm/property.h"
#include "flashvm/worker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REQUIRE(x) do { if (!(x)) { fprintf(stderr, "debug worker line %d: %s\n", __LINE__, #x); exit(EXIT_FAILURE); } } while (0)


/* EN: Native-only notification counter, independent of copied stops.
 * RU: Нативный счётчик уведомлений, независимый от копий остановок. */
struct Fixture
{
    FVM_DebugTasks *tasks;       /* Registry lives until the worker is joined. */
    FVM_PortSync *sync;          /* Protects only revision; never nests the registry lock. */
    unsigned long revision;      /* Advances on each debugger notice. */
    FVM_ExecutionMode mode;      /* Execution policy selected before launch. */
};


/* EN: The registry callback runs under its own lock; only signal the test gate.
 * RU: Колбэк под замком реестра; сигнализировать только условие теста. */
static void notice(void *state)
{
    Fixture &fixture = *static_cast<Fixture *>(state);
    fvm_port_sync_lock(fixture.sync);
    ++fixture.revision;
    fvm_port_sync_signal_all(fixture.sync);
    fvm_port_sync_unlock(fixture.sync);
}


/* EN: Read cursor before sampling registry state; the gate is never held across a registry call.
 * RU: Читать курсор перед снимком реестра; не удерживать gate при вызове реестра. */
static unsigned long revision(Fixture &fixture)
{
    fvm_port_sync_lock(fixture.sync);
    const unsigned long value = fixture.revision;
    fvm_port_sync_unlock(fixture.sync);
    return value;
}


/* EN: Wait for an actual new publication, not a periodic status request.
 * RU: Ждать новой публикации без периодического опроса состояния. */
static void changed(Fixture &fixture, unsigned long before)
{
    fvm_port_sync_lock(fixture.sync);
    while (fixture.revision == before)
    {
        fvm_port_sync_wait(fixture.sync);
    }
    fvm_port_sync_unlock(fixture.sync);
}


/* EN: Run an authored AVM1 closure with a rooted receiver; register only on its native thread.
 * RU: Выполнить исходную AVM1-функцию с корнем receiver; зарегистрироваться в своём потоке. */
static FVM_Result run(FVM_Context *context, const FVM_Value *, FVM_Value *out, void *state)
{
    Fixture &fixture = *static_cast<Fixture *>(state);
    /* Two Push integer / Pop pairs, then End; a step always has a later instruction. */
    const unsigned char code[] = {0x96, 5, 0, 7, 1, 0, 0, 0, 0x17, 0x96, 5, 0, 7, 2, 0, 0, 0, 0x17, 0};
    FVM_Object *receiver = NULL, *function = NULL;
    FVM_Value marker;
    fvm_value_number(&marker, 37);
    REQUIRE(fvm_execution_set_mode(context, fixture.mode, 0) == FVM_OK);
    REQUIRE(fvm_object_create(context, &receiver) == FVM_OK);
    REQUIRE(fvm_gc_pin(context, receiver) == FVM_OK);
    REQUIRE(fvm_object_set(context, receiver, "marker", &marker) == FVM_OK);
    REQUIRE(fvm_function_create_avm1(context, code, sizeof(code), 0, NULL, NULL, &function) == FVM_OK);
    REQUIRE(fvm_gc_pin(context, function) == FVM_OK);
    FVM_DebugTask *task = fvm_debug_task_attach(fixture.tasks, context);
    REQUIRE(task != NULL);
    REQUIRE(fvm_debug_step_action(context) == FVM_OK);
    const FVM_Result result = fvm_function_invoke(context, function, receiver, 0, NULL, out);
    fvm_debug_task_detach(task);
    REQUIRE(fvm_gc_unpin(context, function) == FVM_OK);
    REQUIRE(fvm_gc_unpin(context, receiver) == FVM_OK);
    return result;
}


/* EN: Wait for the worker registration then choose it. No borrowed context escapes.
 * RU: Дождаться регистрации и выбрать worker. Контекст не передаётся наружу. */
static unsigned long select(Fixture &fixture)
{
    FVM_DebugTaskView view;
    for (;;)
    {
        const unsigned long before = revision(fixture);
        fvm_debug_tasks_read(fixture.tasks, &view);
        if (view.count == 1)
        {
            REQUIRE(fvm_debug_task_select(fixture.tasks, view.rows[0].id));
            return view.rows[0].id;
        }
        changed(fixture, before);
    }
}


/* EN: Receive a new stop token for the selected worker through the native notice.
 * RU: Получить новый номер остановки выбранного worker через нативный сигнал. */
static FVM_DebugTaskView stopped(Fixture &fixture, unsigned long old)
{
    FVM_DebugTaskView view;
    for (;;)
    {
        const unsigned long before = revision(fixture);
        fvm_debug_tasks_read(fixture.tasks, &view);
        if (view.stop.stopped && view.stop.stop != old)
        {
            return view;
        }
        changed(fixture, before);
    }
}


/* EN: Extract the stop-local ID of the copied receiver, never a guest address.
 * RU: Извлечь локальный номер receiver из копии, не адрес объекта гостя. */
static unsigned long receiver_id(const FVM_DebugTaskView &view)
{
    const char *row = strstr(view.stop.snapshot, "debug.watch=f0 o");
    while (row)
    {
        const char *end = strchr(row, '\n');
        const char *name = strstr(row, " 74686973 "); /* Hexadecimal "this". */
        unsigned long id = 0;
        if (name && (!end || name < end) && sscanf(row, "debug.watch=f0 o%lu", &id) == 1)
        {
            return id;
        }
        row = end ? strstr(end, "debug.watch=f0 o") : NULL;
    }
    return 0;
}


/* EN: Query valid and absent objects, step, then cancel the stopped worker directly.
 * A second case resumes all workers; native join must not need a debugger timer.
 * RU: Запросить существующий/отсутствующий объект, выполнить шаг, отменить
 * остановленный worker напрямую. Второй случай продолжает группу. */
static void check(FVM_ExecutionMode mode, bool cancel)
{
    Fixture fixture = {fvm_debug_tasks_create(), fvm_port_sync_create(), 0, mode};
    REQUIRE(fixture.tasks && fixture.sync);
    fvm_debug_tasks_set_notice(fixture.tasks, notice, &fixture);
    FVM_Config config;
    FVM_Worker *worker = NULL;
    FVM_Value input;
    fvm_value_undefined(&input);
    REQUIRE(fvm_config_init(&config) == FVM_OK);
    REQUIRE(fvm_worker_run(&config, run, &input, &fixture, &worker) == FVM_OK);
    const unsigned long id = select(fixture);
    const FVM_DebugTaskView first = stopped(fixture, 0);
    FVM_DebugWatchQuery query = {id, first.stop.stop, receiver_id(first), 0};
    FVM_DebugWatchPage page;
    REQUIRE(query.object != 0);
    unsigned long before = revision(fixture);
    REQUIRE(fvm_debug_tasks_poll_watch(fixture.tasks, query, page) == FVM_WATCH_PENDING);
    changed(fixture, before);
    REQUIRE(fvm_debug_tasks_poll_watch(fixture.tasks, query, page) == FVM_WATCH_READY);
    REQUIRE(page.length > 0 && strstr(page.rows, "6d61726b6572")); /* marker */
    query.object = FVM_DEBUG_WATCH_OBJECTS;
    REQUIRE(!fvm_debug_tasks_watch(fixture.tasks, &query, &page));
    REQUIRE(fvm_debug_task_command(fixture.tasks, FVM_DEBUG_TASK_STEP, first.stop.stop, &id) == 1);
    const FVM_DebugTaskView second = stopped(fixture, first.stop.stop);
    REQUIRE(second.stop.stop != first.stop.stop);
    REQUIRE(!fvm_debug_tasks_watch(fixture.tasks, &query, &page)); /* Stale stop. */
    if (cancel)
    {
        REQUIRE(fvm_worker_stop(worker) == FVM_OK);
        REQUIRE(fvm_worker_join(worker, NULL) != FVM_OK);
    }
    else
    {
        fvm_debug_tasks_group(fixture.tasks, 0);
        REQUIRE(fvm_worker_join(worker, NULL) == FVM_OK);
    }
    FVM_DebugTaskView end;
    fvm_debug_tasks_read(fixture.tasks, &end);
    REQUIRE(end.count == 0 && !end.live && !end.stop.stopped);
    fvm_worker_destroy(worker);
    fvm_debug_tasks_destroy(fixture.tasks);
    fvm_port_sync_destroy(fixture.sync);
}


/* EN: Cover cancellation and resumption in both configured execution engines.
 * RU: Проверить отмену и продолжение в обоих доступных движках. */
int main()
{
    check(FVM_EXECUTION_INTERPRETER, true);
    check(FVM_EXECUTION_INTERPRETER, false);
    if (fvm_jit_available())
    {
        check(FVM_EXECUTION_JIT, true);
        check(FVM_EXECUTION_JIT, false);
    }
    puts("PASS debug worker event waits, Watch, step, cancel and group resume");
    return EXIT_SUCCESS;
}

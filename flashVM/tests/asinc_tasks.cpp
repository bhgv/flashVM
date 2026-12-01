/* Copyright (c) 2026 bhgv
 * EN: Check script launch, cooperative cancellation and optional compiled AS2 SWF.
 * RU: Проверка запуска из AS, кооперативной отмены и необязательного SWF из AS2.
 */
#include "flashvm/async.h"
#include "flashvm/avm1.h"
#include "flashvm/execution.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/timers.h"
#include "../src/core/runtime.hpp"
#include "../ports/thread_port.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>


/* EN: Fail once with the violated case name.
 * RU: Завершиться с именем нарушенного сценария. */
static void check(bool valid, const char *message)
{
    if (!valid)
    {
        std::fprintf(stderr, "asinc task: %s\n", message);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Borrow an own value from a still-rooted object.
 * RU: Прочитать значение из удерживаемого объекта. */
static FVM_Value get(FVM_Context *context, FVM_Object *object, const char *name)
{
    FVM_Value result;
    check(fvm_object_get(context, object, name, &result) == FVM_OK, name);
    return result;
}


/* EN: Ask the script handle for a completion snapshot with a bounded test deadline.
 * RU: Получить итоговый снимок задачи с ограничением времени прогона. */
static FVM_Value finish(FVM_Context *context, FVM_Object *task, FVM_Result expected)
{
    for (unsigned n = 0; n < 3000; ++n)
    {
        FVM_Value result;
        check(fvm_object_call(context, task, "poll", 0, 0, &result) == FVM_OK &&
              result.type == FVM_VALUE_OBJECT, "poll result");
        FVM_Value done = get(context, result.object, "done");
        if (done.type == FVM_VALUE_BOOLEAN && done.boolean)
        {
            FVM_Value status = get(context, result.object, "status");
            check(status.type == FVM_VALUE_NUMBER && status.number == expected, "completion status");
            return get(context, result.object, "value");
        }
        fvm_port_thread_sleep_us(1000);
    }
    check(false, "worker did not complete");
    FVM_Value result;
    fvm_value_undefined(&result);
    return result;
}


/* EN: Snapshot a closure at launch and then cancel a native worker loop.
 * RU: Скопировать захват замыкания при запуске, затем остановить цикл потока. */
static void check_tasks(FVM_Context *context)
{
    const unsigned char actions[] = {0x96, 3, 0, 0, 'n', 0, 0x1c, 0x3e, 0};
    const unsigned char loop[] = {0x99, 2, 0, 0xfb, 0xff, 0};
    FVM_Object *capture = 0;
    FVM_Object *entry = 0;
    FVM_Value space, argument, task, value;

    check(fvm_get_global(context, "Async", &space) == FVM_OK && space.type == FVM_VALUE_OBJECT, "space");
    check(fvm_object_create(context, &capture) == FVM_OK &&
          fvm_gc_pin(context, capture) == FVM_OK, "capture");
    check(fvm_value_string(&value, "before") == FVM_OK &&
          fvm_object_set(context, capture, "n", &value) == FVM_OK, "initial capture");
    check(fvm_function_create_avm1(context, actions, sizeof(actions), 0, 0, capture, &entry) == FVM_OK,
          "closure");
    fvm_value_undefined(&argument);
    argument.type = FVM_VALUE_OBJECT;
    argument.object = entry;

    const char counted[] = {'o', 's', '\0', 'f', 'v', 'm'};
    check(fvm_value_string_bytes(&value, counted, sizeof(counted)) == FVM_OK &&
          fvm_object_set(context, capture, "n", &value) == FVM_OK, "change before call");
    check(fvm_object_call(context, space.object, "run", 1, &argument, &task) == FVM_OK &&
          fvm_gc_pin(context, task.object) == FVM_OK, "start on call");
    check(fvm_value_string(&value, "after") == FVM_OK &&
          fvm_object_set(context, capture, "n", &value) == FVM_OK, "mutate after launch");
    value = finish(context, task.object, FVM_OK);
    check(value.type == FVM_VALUE_STRING && fvm_value_string_size(&value) == sizeof(counted) &&
          !std::memcmp(value.string, counted, sizeof(counted)), "owned counted result of copied capture");
    fvm_gc_unpin(context, task.object);
    fvm_gc_unpin(context, capture);

    check(fvm_function_create_avm1(context, loop, sizeof(loop), 0, 0, 0, &entry) == FVM_OK,
          "worker loop");
    argument.object = entry;
    check(fvm_object_call(context, space.object, "run", 1, &argument, &task) == FVM_OK &&
          fvm_gc_pin(context, task.object) == FVM_OK, "run loop");
    check(fvm_object_call(context, task.object, "poll", 0, 0, &value) == FVM_OK &&
          !get(context, value.object, "done").boolean, "owner polls while loop runs");
    check(fvm_object_call(context, task.object, "cancel", 0, 0, &value) == FVM_OK,
          "request stop");
    check(finish(context, task.object, FVM_ERROR).type == FVM_VALUE_UNDEFINED,
          "cancelled worker has no result");
    fvm_gc_unpin(context, task.object);
    check(fvm_gc_collect(context, 0) == FVM_OK, "release stopped workers");
}


/* [GC:] EN: Keep more than one live-worker quota of completed wrappers and
 * check the owner drops its native list before those wrappers are released.
 * RU: Удержать больше завершённых обёрток, чем допускается активных потоков,
 * и проверить освобождение списка владельца до снятия обёрток. */
static void check_retirement(FVM_Context *context)
{
    const unsigned int count = 24;
    const unsigned char read_capture[] = {0x96, 3, 0, 0, 'x', 0, 0x1c, 0x3e, 0};
    const char counted[] = {'t', '\0', 'a', 's', 'k'};
    FVM_Object *scope = 0;
    FVM_Value space, value, entry, tasks[count];
    unsigned int delivered = 0;

    check(fvm_get_global(context, "Async", &space) == FVM_OK && space.type == FVM_VALUE_OBJECT,
          "get Async for retained wrappers");
    check(fvm_object_create(context, &scope) == FVM_OK && fvm_gc_pin(context, scope) == FVM_OK &&
          fvm_value_string_bytes(&value, counted, sizeof(counted)) == FVM_OK &&
          fvm_object_set(context, scope, "x", &value) == FVM_OK, "root counted input");
    fvm_value_undefined(&entry);
    entry.type = FVM_VALUE_OBJECT;
    check(fvm_function_create_avm1(context, read_capture, sizeof(read_capture), 0, 0, scope, &entry.object) == FVM_OK &&
          fvm_gc_pin(context, entry.object) == FVM_OK, "root worker function");
    for (unsigned int i = 0; i < count; ++i)
    {
        check(fvm_object_call(context, space.object, "run", 1, &entry, &tasks[i]) == FVM_OK &&
              fvm_gc_pin(context, tasks[i].object) == FVM_OK, "retain a worker wrapper");
        finish(context, tasks[i].object, FVM_OK);
        check(fvm_timers_poll(context, &delivered) == FVM_OK && !context->async_tasks,
              "native owner list is empty after finishing");
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        check(fvm_object_call(context, tasks[i].object, "cancel", 0, 0, &value) == FVM_OK,
              "cancel is harmless after native retirement");
        value = finish(context, tasks[i].object, FVM_OK);
        check(value.type == FVM_VALUE_STRING && fvm_value_string_size(&value) == sizeof(counted) &&
              !std::memcmp(value.string, counted, sizeof(counted)), "detached counted result remains readable");
        fvm_gc_unpin(context, tasks[i].object);
    }
    fvm_gc_unpin(context, entry.object);
    fvm_gc_unpin(context, scope);
    check(fvm_gc_collect(context, 0) == FVM_OK, "release detached completed wrappers");
}


/* EN: Snapshot a shared node once even across the closure and an explicit argument.
 * RU: Скопировать общий узел один раз для замыкания и переданного аргумента. */
static void check_argument_graph(FVM_Context *context)
{
    const unsigned char compare[] = {0x96, 3, 0, 0, 'x', 0, 0x1c,
        0x96, 3, 0, 0, 'y', 0, 0x1c, 0x66, 0x3e, 0};
    const char *formals[] = {"y"};
    FVM_Object *environment = 0;
    FVM_Object *entry = 0;
    FVM_Value space, args[2], task;
    fvm_value_undefined(args);
    fvm_value_undefined(args + 1);
    args[0].type = FVM_VALUE_OBJECT;
    args[1].type = FVM_VALUE_OBJECT;
    check(fvm_get_global(context, "Async", &space) == FVM_OK && space.type == FVM_VALUE_OBJECT,
          "get Async for copied arguments");
    check(fvm_object_create(context, &environment) == FVM_OK &&
          fvm_gc_pin(context, environment) == FVM_OK, "root environment");
    check(fvm_object_create(context, &args[1].object) == FVM_OK &&
          fvm_object_set(context, environment, "x", args + 1) == FVM_OK, "capture argument alias");
    check(fvm_function_create_avm1(context, compare, sizeof(compare), 1, formals, environment,
          &entry) == FVM_OK, "create argument entry");
    args[0].object = entry;
    check(fvm_object_call(context, space.object, "run", 2, args, &task) == FVM_OK &&
          fvm_gc_pin(context, task.object) == FVM_OK, "start with argument graph");
    FVM_Value result = finish(context, task.object, FVM_OK);
    check(result.type == FVM_VALUE_BOOLEAN && result.boolean, "closure and argument keep one identity");
    fvm_gc_unpin(context, task.object);
    fvm_gc_unpin(context, environment);
}


/* EN: Validate the worker's copied version and the absence of a loaded asset.
 * RU: Проверить скопированную версию потока и отсутствие загруженного ресурса. */
static FVM_Result movie_profile(FVM_Context *worker, void *version)
{
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    return worker->swf_loaded && worker->swf_info.version == *static_cast<unsigned char *>(version) &&
        !worker->swf_info.frame_count && fvm_swf_info(worker, &info) == FVM_UNSUPPORTED &&
        fvm_swf_execute_actions(worker) == FVM_ERROR ? FVM_OK : FVM_ERROR;
}


/* EN: Compare the same AVM1 body inline and on an OS worker in a loaded SWF.
 * RU: Сравнить один и тот же блок AVM1 в загруженном SWF и в отдельном потоке. */
static void check_movie_policy(FVM_Runtime *runtime, unsigned char version, FVM_ExecutionMode mode)
{
    unsigned char movie[] = {'F', 'W', 'S', version, 16, 0, 0, 0, 0x08, 0, 0, 12, 1, 0, 0, 0};
    const unsigned char shift[] = {0x96, 10, 0, 7, 0xff, 0xff, 0xff, 0xff, 7, 0, 0, 0, 0, 0x65, 0x3e, 0};
    FVM_Context *context = 0;
    check(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
          fvm_async_install(context) == FVM_OK && fvm_load_memory(context, movie, sizeof(movie)) == FVM_OK &&
          fvm_execution_set_mode(context, mode, 0) == FVM_OK, "load the test SWF and execution mode");
    FVM_AsyncWorkerSetup setup = FVM_AsyncWorkerSetup();
    setup.install = movie_profile;
    setup.state = &version;
    fvm_async_worker_setup(context, &setup);

    FVM_Value space, body, task, direct;
    fvm_value_undefined(&body);
    body.type = FVM_VALUE_OBJECT;
    check(fvm_get_global(context, "Async", &space) == FVM_OK &&
          fvm_function_create_avm1(context, shift, sizeof(shift), 0, 0, 0, &body.object) == FVM_OK &&
          fvm_gc_pin(context, body.object) == FVM_OK, "create a shared AVM1 fixture body");
    const double expected = version == 8 ? -1 : 4294967295.0;
    check(fvm_function_invoke(context, body.object, 0, 0, 0, &direct) == FVM_OK &&
          direct.type == FVM_VALUE_NUMBER && direct.number == expected, "inline SWF unsigned shift behavior");
    check(fvm_object_call(context, space.object, "run", 1, &body, &task) == FVM_OK &&
          fvm_gc_pin(context, task.object) == FVM_OK, "launch the same function on its worker");
    FVM_Value result = finish(context, task.object, FVM_OK);
    check(result.type == FVM_VALUE_NUMBER && result.number == expected, "worker preserves SWF unsigned shift behavior");
    fvm_gc_unpin(context, task.object);
    fvm_gc_unpin(context, body.object);
    fvm_context_destroy(context);
}


/* EN: Execute the actual SWF from the AS2/FIR/SWL pipeline without frame advances after launch.
 * RU: Исполнить SWF из цепочки AS2/FIR/SWL без тактов кадров после запуска задачи. */
static void check_compiled(FVM_Context *context, const char *path)
{
    unsigned char bytes[4096];
    std::FILE *file = std::fopen(path, "rb");
    check(file != 0, "open compiled SWF");
    const size_t size = std::fread(bytes, 1, sizeof(bytes), file);
    check(std::feof(file) && !std::ferror(file), "small complete SWF");
    std::fclose(file);
    FVM_Object *root = 0;
    check(fvm_load_memory(context, bytes, size) == FVM_OK &&
          fvm_movieclip_load_swf(context, bytes, size, "_root", &root) == FVM_OK &&
          fvm_gc_pin(context, root) == FVM_OK &&
          fvm_movieclip_advance(context, root, 1) == FVM_OK, "install compiled function");
    FVM_Value task;
    FVM_Value method = get(context, root, "compute");
    check(method.type == FVM_VALUE_OBJECT, "installed compiled entry");
    FVM_Value start, args[3];
    fvm_value_number(&start, 40);
    fvm_value_undefined(args);
    args[0].type = FVM_VALUE_OBJECT;
    check(fvm_object_create(context, &args[0].object) == FVM_OK &&
          fvm_gc_pin(context, args[0].object) == FVM_OK &&
          fvm_object_set(context, args[0].object, "score", &start) == FVM_OK, "construct caller object");
    args[1] = args[0];
    fvm_value_number(args + 2, 2);
    check(fvm_function_invoke(context, method.object, root, 2, args, &task) == FVM_INVALID_ARGUMENT,
          "compiled task rejects wrong arity");
    FVM_Result started = fvm_function_invoke(context, method.object, root, 3, args, &task);
    if (started != FVM_OK)
    {
        std::fprintf(stderr, "invoke compute: %d\n", (int)started);
    }
    check(started == FVM_OK && fvm_gc_pin(context, task.object) == FVM_OK, "invoke compiled entry");
    FVM_Value result = finish(context, task.object, FVM_OK);
    check(result.type == FVM_VALUE_NUMBER && result.number == 42, "read worker mutation through aliased input");
    result = get(context, args[0].object, "score");
    check(result.type == FVM_VALUE_NUMBER && result.number == 40,
          "worker mutation stayed in worker heap");
    fvm_gc_unpin(context, args[0].object);
    fvm_gc_unpin(context, task.object);
    fvm_gc_unpin(context, root);
}


/* EN: Own the test context. With a path argument, also load the linked fixture.
 * RU: Владеть контекстом теста. При аргументе-пути также загрузить слинкованный SWF. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    check(fvm_config_init(&config) == FVM_OK &&
          fvm_runtime_create(&config, &runtime) == FVM_OK &&
          fvm_context_create(runtime, &context) == FVM_OK &&
          fvm_standard_install(context) == FVM_OK &&
          fvm_async_install(context) == FVM_OK, "install harness");
    check_tasks(context);
    check_argument_graph(context);
    check_retirement(context);
    check_movie_policy(runtime, 7, FVM_EXECUTION_INTERPRETER);
    check_movie_policy(runtime, 8, FVM_EXECUTION_INTERPRETER);
#ifdef JIT
    check_movie_policy(runtime, 7, FVM_EXECUTION_JIT);
    check_movie_policy(runtime, 8, FVM_EXECUTION_JIT);
#endif
    if (argc == 2)
    {
        check_compiled(context, argv[1]);
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    std::puts("PASS deferred asinc launch, detached capture, nonblocking status, cancellation and counted result retirement");
    return EXIT_SUCCESS;
}

/* Copyright (c) 2026 bhgv
 * EN: Run AS3 tasks and owner callbacks through an in-memory SWF 9.
 * RU: Запустить задачи AS3 и обработчики владельца через SWF 9 в памяти.
 */
#include "avm2_fixture.hpp"
#include "../ports/channel_sync.h"
#include "../ports/thread_port.h"
#include "../src/core/runtime.hpp"
#include "../src/standard/async_tasks.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/exception.h"
#include "flashvm/timers.h"
#ifdef FVM_TEST_ASYNC_STYX
#include "flashvm/styxrpc_channel.h"
#endif
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;

enum Name
{
    TraceName = 1, Channel, Async, Task, TaskResult, Table, Function, Int, Run, Poll, Cancel, Post, OnDone,
    Done, Status, Value, Seed, Total, Factory, Completed, Cancelled, Posted, Send, Recv, First, Second, Token, Item,
    Fail, Count
};

enum Text
{
    Flashvm = Count, WorkerMessage, PostedMessage, UnwantedMessage, LocalMode
};

enum Variant
{
    Local,   /* Transfer a buffered native channel in the process. */
    Styx,    /* Transfer a private StyxRPC enrollment through the configured session. */
    Retire,  /* Leave one worker waiting and replace its movie. */
    Fault    /* Deliver an exception from a package function as a task failure. */
};


/* EN: Build one ABC with a captured integer, a scalar package slot and a native channel.
 * RU: Собрать ABC с захваченным числом, скалярным слотом пакета и нативным каналом. */
Bytes script(Variant variant)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Channel", "Async", "Task", "TaskResult", "Table", "Function", "int",
        "run", "poll", "cancel", "post", "onDone", "done", "status", "value", "seed", "total",
        "factory", "completed", "cancelled", "posted", "send", "recv", "first", "second", "token", "item", "fail",
        "flashvm", "worker", "posted!", "unexpected!", "local"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {4, 0x16, 0, 0x16, Flashvm, 0x05, 0, 0, Count};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    for (unsigned char i = TraceName; i < Count; ++i)
    {
        const unsigned char space = i >= Channel && i <= Table ? 2 : (i == Seed ? 3 : 1);
        const unsigned char name[] = {0x07, space, i};
        abc.insert(abc.end(), name, name + sizeof(name));
    }
    const unsigned char declarations[] = {
        7, 0, 0, 0, 0, 1, Function, Int, 0, 2, 2, Int, 0, Table, 0, 0,
        1, 0, TaskResult, 0, 0, 1, 0, TaskResult, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 1, 0, 8,
        Total, 0, 1, Int, 0, Factory, 1, 0, 1, Completed, 1, 0, 3,
        Cancelled, 1, 0, 4, Posted, 1, 0, 5,
        First, 0, 2, Task, 0, Second, 0, 3, Task, 0, Fail, 1, 0, 6,
        7
    };
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    const unsigned char setup[] = {
        0xd0, 0x30, 0xd0, 0x24, 20, 0x6d, 1,
        0x5d, Table, 0x4a, Table, 0, 0x63, 4, 0x62, 4, 0x24, 2, 0x61, Item
    };
    Bytes entry(setup, setup + sizeof(setup));
    const unsigned char native_queues[] = {
        0x5d, Channel, 0x2c, LocalMode, 0x24, 1, 0x4a, Channel, 2, 0xd5,
        0x5d, Channel, 0x2c, LocalMode, 0x24, 1, 0x4a, Channel, 2, 0xd6
    };
    const unsigned char styx_queues[] = {
        0x5d, Channel, 0x24, 1, 0x4a, Channel, 1, 0xd5,
        0x5d, Channel, 0x24, 1, 0x4a, Channel, 1, 0xd6
    };
    if (variant == Styx)
    {
        entry.insert(entry.end(), styx_queues, styx_queues + sizeof(styx_queues));
    }
    else
    {
        entry.insert(entry.end(), native_queues, native_queues + sizeof(native_queues));
    }
    const unsigned char launch[] = {0x60, Async, 0x5d, Factory, 0x24, 10, 0x4c, Factory, 1, 0xd1};
    entry.insert(entry.end(), launch, launch + sizeof(launch));
    const unsigned char token[] = {0x66, Token};
    if (variant == Styx)
    {
        entry.insert(entry.end(), token, token + sizeof(token));
    }
    const unsigned char first_task[] = {
        0x62, 4, 0x46, Run, 3, 0x80, Task, 0xd7,
        0xd0, 0xd3, 0x6d, 2,
        0x5d, TraceName, 0xd3, 0x46, Poll, 0, 0x66, Done, 0x4f, TraceName, 1,
        0xd3, 0x60, Completed, 0x4f, OnDone, 1
    };
    entry.insert(entry.end(), first_task, first_task + sizeof(first_task));
    const unsigned char finish[] = {
        0x62, 4, 0x46, Run, 3, 0x80, Task, 0xd7,
        0xd0, 0xd3, 0x6d, 3,
        0xd3, 0x60, Cancelled, 0x4f, OnDone, 1, 0xd3, 0x4f, Cancel, 0,
        0x60, Async, 0x60, Posted, 0x2c, PostedMessage, 0x4f, Post, 2,
        0x60, Async, 0x60, Async, 0x60, Posted, 0x2c, UnwantedMessage, 0x46, Post, 2, 0x4f, Cancel, 1,
        0xd0, 0x24, 99, 0x6d, 1, 0x62, 4, 0x24, 99, 0x61, Item, 0xd1, 0x24, 10, 0x4f, Send, 1
    };
    if (variant != Retire)
    {
        const unsigned char another[] = {0x60, Async, 0x5d, Factory, 0x24, 30, 0x4c, Factory, 1, 0xd2};
        entry.insert(entry.end(), another, another + sizeof(another));
        if (variant == Styx)
        {
            entry.insert(entry.end(), token, token + sizeof(token));
        }
        entry.insert(entry.end(), finish, finish + sizeof(finish));
    }
    entry.push_back(0x47);
    if (variant == Fault)
    {
        const unsigned char fault[] = {0xd0, 0x30, 0x60, Async, 0x60, Fail, 0x46, Run, 1, 0x80, Task, 0xd7,
            0xd0, 0xd3, 0x6d, 2, 0xd3, 0x60, Completed, 0x4f, OnDone, 1, 0x47};
        entry.assign(fault, fault + sizeof(fault));
    }
    body(abc, 0, 4, 5, 0, 1, &entry[0], entry.size());
    const unsigned char factory[] = {0x57, 0x2a, 0x30, 0xd1, 0x61, Seed, 0x40, 2, 0x48};
    body(abc, 1, 2, 2, 1, 2, factory, sizeof(factory));
    abc.back() = 1;
    const unsigned char capture[] = {Seed, 0, 1, Int, 0};
    abc.insert(abc.end(), capture, capture + sizeof(capture));
    const unsigned char announce[] = {0x5d, TraceName, 0x2c, WorkerMessage, 0x4f, TraceName, 1};
    Bytes worker(announce, announce + sizeof(announce));
    if (variant == Styx)
    {
        const unsigned char join[] = {0x5d, Channel, 0xd1, 0x4a, Channel, 1, 0xd5};
        worker.insert(worker.end(), join, join + sizeof(join));
    }
    const unsigned char sum[] = {
        0x60, Seed, 0x60, Total, 0xc5, 0xd1, 0x46, Recv, 0, 0x73, 0xc5,
        0xd2, 0x66, Item, 0x73, 0xc5, 0x48
    };
    worker.insert(worker.end(), sum, sum + sizeof(sum));
    body(abc, 2, 2, 3, 2, 2, &worker[0], worker.size());
    const unsigned char completed[] = {
        0x5d, TraceName, 0xd1, 0x66, Done, 0xd1, 0x66, Status, 0xd1, 0x66, Value, 0x4f, TraceName, 3, 0x47
    };
    body(abc, 3, 4, 2, 1, 1, completed, sizeof(completed));
    const unsigned char cancelled[] = {
        0x5d, TraceName, 0xd1, 0x66, Done, 0xd1, 0x66, Status, 0x4f, TraceName, 2, 0x47
    };
    body(abc, 4, 3, 2, 1, 1, cancelled, sizeof(cancelled));
    const unsigned char posted[] = {0x5d, TraceName, 0xd1, 0x4f, TraceName, 1, 0x47};
    body(abc, 5, 2, 2, 1, 1, posted, sizeof(posted));
    const unsigned char failure[] = {0x5d, TraceName, 0x2c, WorkerMessage, 0x4f, TraceName, 1, 0x24, 13, 0x03};
    body(abc, 6, 2, 1, 1, 1, failure, sizeof(failure));
    return abc;
}


/* EN: Keep worker trace verification separate from the owner-thread observations.
 * RU: Проверять трассировку потока отдельно от наблюдений владельца. */
struct Probe
{
    FVM_Context *owner;
    bool native;
    FVM_PortSync *sync;
    bool entered;               /* Worker has reached its trace before reading the channel. */
    FVM_AsyncWorkerSetup host;   /* Optional inherited StyxRPC setup. */
    std::vector<std::string> lines;
};


/* EN: Check the real active backend in the newly installed worker context.
 * RU: Проверить фактический текущий режим в новом контексте потока. */
FVM_Result observe_worker(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *,
                          void *state)
{
    Probe &probe = *static_cast<Probe *>(state);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    if (context == probe.owner || count != 1 || args[0].type != FVM_VALUE_STRING ||
        std::strcmp(args[0].string, "worker") || fvm_execution_get_stats(context, &stats) != FVM_OK)
    {
        return FVM_ERROR;
    }
    const bool expected_mode = probe.native ? stats.native_entries == 1 && !stats.interpreter_entries :
        stats.interpreter_entries == 1 && !stats.native_entries;
    if (!expected_mode)
    {
        return FVM_ERROR;
    }
    fvm_port_sync_lock(probe.sync);
    probe.entered = true;
    fvm_port_sync_signal_all(probe.sync);
    fvm_port_sync_unlock(probe.sync);
    return FVM_OK;
}


/* EN: Attach the same trace probe to every worker launched by the owner movie.
 * RU: Подключить ту же проверку трассировки ко всем потокам фильма. */
FVM_Result install(FVM_Context *context, void *state)
{
    const FVM_AsyncWorkerSetup &host = static_cast<Probe *>(state)->host;
    const FVM_Result result = host.install ? host.install(context, host.state) : FVM_OK;
    return result == FVM_OK ? fvm_avm1_set_trace_rooted(context, observe_worker, state, 0) : result;
}


/* EN: Save a trace on the owner thread. RU: Сохранить сообщение в потоке владельца. */
FVM_Result observe_owner(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *,
                         void *state)
{
    Probe &probe = *static_cast<Probe *>(state);
    if (context != probe.owner || count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    probe.lines.push_back(std::string(args[0].string, fvm_value_string_size(args)));
    return FVM_OK;
}


/* EN: Pump owner completions and verify cancellation, launch-time state and actual worker execution.
 * RU: Доставить завершения на владельца и проверить отмену, снимок состояния и исполнение потока. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, Variant variant)
{
    const Bytes image = movie(script(variant), 0);
    Probe probe;
    probe.owner = 0;
    probe.native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    probe.sync = fvm_port_sync_create();
    probe.entered = false;
    FVM_Object *root = 0;
    const bool ready = probe.sync && fvm_context_create(runtime, &probe.owner) == FVM_OK &&
        fvm_execution_set_mode(probe.owner, mode, 0) == FVM_OK &&
        fvm_load_memory(probe.owner, &image[0], image.size()) == FVM_OK &&
        fvm_standard_install(probe.owner) == FVM_OK && fvm_swf_root(probe.owner, &root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(probe.owner, observe_owner, &probe, 0) == FVM_OK;
    FVM_Result result = ready ? FVM_OK : FVM_ERROR;
#ifdef FVM_TEST_ASYNC_STYX
    if (result == FVM_OK && variant == Styx)
    {
        result = fvm_styxrpc_local_channels(probe.owner);
    }
#endif
    if (result == FVM_OK)
    {
        probe.host = probe.owner->async_setup;
        FVM_AsyncWorkerSetup setup = probe.host;
        setup.install = install;
        setup.state = &probe;
        fvm_async_worker_setup(probe.owner, &setup);
        result = fvm_movieclip_advance(probe.owner, root, 1);
    }
    if (result == FVM_OK && variant == Retire)
    {
        fvm_port_sync_lock(probe.sync);
        while (!probe.entered && fvm_port_sync_wait_ms(probe.sync, 5000))
        {
        }
        const bool entered = probe.entered;
        fvm_port_sync_unlock(probe.sync);
        result = entered && fvm_async_tasks_reap(probe.owner, false) == 1 ?
            fvm_load_memory(probe.owner, &image[0], image.size()) : FVM_ERROR;
    }
    for (unsigned int i = 0; result == FVM_OK && i < 5000; ++i)
    {
        unsigned int delivered;
        result = fvm_timers_poll(probe.owner, &delivered);
        const size_t expected_traces = variant == Local || variant == Styx ? 4 : 1;
        if (variant == Retire ? !probe.owner->async_tasks : probe.lines.size() >= expected_traces)
        {
            break;
        }
        fvm_port_thread_sleep_us(1000);
    }
    bool posted = false, completed = false, cancelled = false;
    for (size_t i = 1; i < probe.lines.size(); ++i)
    {
        posted = posted || probe.lines[i] == "posted!";
        completed = completed || probe.lines[i] == "true 0 42";
        cancelled = cancelled || probe.lines[i] == "true -1" || probe.lines[i] == "true -6";
    }
    bool expected = probe.lines.size() == 4 && probe.lines[0] == "false" && posted && completed && cancelled;
    if (variant == Retire)
    {
        expected = probe.lines.size() == 1 && probe.lines[0] == "false" && !probe.owner->async_tasks;
    }
    else if (variant == Fault)
    {
        expected = probe.lines.size() == 1 && probe.lines[0] == "true -6 undefined";
    }
    const bool passed = result == FVM_OK && expected;
    if (!passed)
    {
        std::fprintf(stderr, "AS3 task variant %d mode %d returned %d and %lu trace lines\n", variant, mode, result,
                     static_cast<unsigned long>(probe.lines.size()));
        for (size_t i = 0; i < probe.lines.size(); ++i)
        {
            std::fprintf(stderr, "trace: %s\n", probe.lines[i].c_str());
        }
        FVM_ExceptionInfo problem;
        if (probe.owner && fvm_exception_info(probe.owner, &problem) == FVM_OK)
        {
            std::fprintf(stderr, "%s %s\n", problem.operation, problem.message);
        }
    }
    else
    {
        std::printf("AS3 task variant %d ran in %s\n", variant,
                    probe.native ? "native AVM2 code" : "the AVM2 interpreter");
    }
    fvm_context_destroy(probe.owner);
    fvm_port_sync_destroy(probe.sync);
    return passed;
}
}


/* EN: Verify both AVM2 modes. RU: Проверить оба режима AVM2. */
int main()
{
    FVM_Runtime *runtime = 0;
    FVM_Config config;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = run(runtime, FVM_EXECUTION_INTERPRETER, Local) && run(runtime, FVM_EXECUTION_JIT, Local) &&
        run(runtime, FVM_EXECUTION_INTERPRETER, Retire) && run(runtime, FVM_EXECUTION_JIT, Retire) &&
        run(runtime, FVM_EXECUTION_INTERPRETER, Fault) && run(runtime, FVM_EXECUTION_JIT, Fault);
#ifdef FVM_TEST_ASYNC_STYX
    passed = passed && run(runtime, FVM_EXECUTION_INTERPRETER, Styx) && run(runtime, FVM_EXECUTION_JIT, Styx);
#endif
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

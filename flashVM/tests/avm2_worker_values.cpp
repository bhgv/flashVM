/* Copyright (c) 2026 bhgv
 * EN: Exercise AVM2 object results and explicit cell leases in both execution modes.
 * RU: Проверить результаты-объекты и явные ссылки на ячейки в обоих режимах AVM2.
 */
#include "avm2_fixture.hpp"
#include "../ports/thread_port.h"
#include "../src/core/runtime.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/timers.h"
#ifdef FVM_TEST_ASYNC_STYX
#include "flashvm/styxrpc_channel.h"
#endif
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;

enum Variant
{
    Graph,      /* Return a modified copy with aliases, a cycle and a local queue. */
    Shared,     /* Use the same live reference in a worker argument and a capture. */
    Created,    /* Return a live reference created entirely in the worker. */
    Queued,     /* Pass a Ref through a native queue and exercise a shared mutex. */
    Paired      /* Exchange cell leases directly with a real DisVM program. */
};

enum Name
{
    TraceName = 1, Async, Task, TaskResult, Ref, Table, Channel, Mutex,
    Run, OnDone, Poll, Post, Value, Done, Status, Work, Arrived, Recheck,
    Source, Handle, Amount, Link, Alias, Queue, Send, Recv, Open, Close,
    Gate, Set, Touch, Array, Late, Count
};

enum Text
{
    Flashvm = Count, LocalMode, WorkerMessage, Payload, PairPath
};


/* EN: Append one sequence of instructions or pool entries to bytes.
 * RU: Добавить последовательность инструкций или элементов пула к bytes. */
template <size_t N>
void append(Bytes &bytes, const unsigned char (&data)[N])
{
    bytes.insert(bytes.end(), data, data + N);
}


/* EN: Start the worker from live frame code and keep the task on the script global.
 * RU: Запустить поток из кода кадра и сохранить задачу в глобале скрипта. */
Bytes initializer(Variant variant)
{
    Bytes code;
    const unsigned char source[] = {
        0xd0, 0x30, 0x5d, Table, 0x4a, Table, 0, 0xd5,
        0xd1, 0x24, 3, 0x61, Amount,
        0xd0, 0xd1, 0x6d, 1
    };
    append(code, source);
    const unsigned char reference[] = {
        0x5d, Ref, 0xd1, 0x2c, Amount, 0x4a, Ref, 2, 0x80, Ref, 0xd6,
        0xd2, 0x24, 4, 0x61, Value
    };
    append(code, reference);
    if (variant == Paired)
    {
        const unsigned char exchange[] = {
            0x60, Channel, 0x2c, PairPath, 0x46, Open, 1, 0x80, Channel, 0xd7,
            0xd3, 0xd2, 0x4f, Send, 1, 0xd3, 0x4f, Recv, 0,
            0xd2, 0xd2, 0x66, Value, 0x73, 0xc0, 0x61, Value,
            0xd3, 0xd2, 0x4f, Send, 1,
            0xd3, 0x46, Recv, 0, 0x80, Ref, 0xd6,
            0xd2, 0x25, 0xab, 1, 0x24, 3, 0xa3, 0x61, Value, /* Publish 171 / 3 through the imported cell. */
            0xd3, 0xd2, 0x4f, Send, 1, 0xd3, 0x4f, Close, 0, 0x47
        };
        append(code, exchange);
        return code;
    }
    if (variant == Shared)
    {
        const unsigned char start[] = {
            0x57, 0x2a, 0x30, 0xd2, 0x61, Alias, /* Capture the same Ref that will be passed explicitly. */
            0x5d, Channel, 0x2c, LocalMode, 0x24, 1, 0x4a, Channel, 2, 0xd7,
            0x60, Async, 0x40, 1, 0xd2, 0xd3, 0x46, Run, 3, 0x80, Task, 0x63, 4,
            0xd1, 0x24, 41, 0x61, Amount,
            0xd3, 0x26, 0x4f, Send, 1
        };
        append(code, start);
    }
    else if (variant == Queued)
    {
        const unsigned char start[] = {
            0xd1, 0x2c, Link, 0x24, 41, 0x56, 1, 0x80, Array, 0x55, 1, 0x61, Amount,
            0x5d, Channel, 0x2c, LocalMode, 0x24, 1, 0x4a, Channel, 2, 0xd7,
            0xd3, 0xd2, 0x4f, Send, 1,
            0x5d, Mutex, 0x4a, Mutex, 0, 0xd6,
            0xd0, 0xd2, 0x6d, 3,
            0x60, Async, 0x60, Work, 0xd3, 0xd2, 0x46, Run, 3, 0x80, Task, 0x63, 4
        };
        append(code, start);
    }
    else if (variant == Graph)
    {
        const unsigned char start[] = {0x60, Async, 0x60, Work, 0xd1, 0x46, Run, 2, 0x80, Task, 0x63, 4};
        append(code, start);
    }
    else
    {
        const unsigned char start[] = {0x60, Async, 0x60, Work, 0x46, Run, 1, 0x80, Task, 0x63, 4};
        append(code, start);
    }
    const unsigned char subscribe[] = {
        0xd0, 0x62, 4, 0x6d, 2, 0x62, 4, 0x60, Arrived, 0x4f, OnDone, 1, 0x47
    };
    append(code, subscribe);
    return code;
}


/* EN: Return a graph or a reference and report the active backend to the test host.
 * RU: Вернуть граф или ссылку и сообщить хосту теста текущий режим исполнения. */
Bytes worker_body(Variant variant)
{
    const unsigned char announce[] = {0x5d, TraceName, 0x2c, WorkerMessage, 0x4f, TraceName, 1};
    Bytes code(announce, announce + sizeof(announce));
    if (variant == Graph)
    {
        const unsigned char graph[] = {
            0xd1, 0x24, 30, 0x61, Amount,
            0x5d, Table, 0x4a, Table, 0, 0xd6,
            0xd1, 0xd2, 0x61, Link, 0xd1, 0xd2, 0x61, Alias, 0xd2, 0xd1, 0x61, Link,
            0x5d, Channel, 0x2c, LocalMode, 0x24, 1, 0x4a, Channel, 2, 0xd6,
            0xd2, 0x2c, Payload, 0x4f, Send, 1,
            0xd1, 0xd2, 0x61, Queue, 0xd1, 0x48
        };
        append(code, graph);
    }
    else if (variant == Shared)
    {
        const unsigned char shared[] = {
            0xd2, 0x4f, Recv, 0,
            0xd1, 0x60, Alias, 0xac, 0x11, 3, 0, 0, 0x24, 9, 0x03,
            0xd1, 0xd1, 0x66, Value, 0x73, 0xc0, 0x61, Value, 0xd1, 0x48
        };
        append(code, shared);
    }
    else if (variant == Queued)
    {
        const unsigned char queued[] = {
            0xd1, 0x46, Recv, 0, 0xd7,
            0xd3, 0xb2, Ref, 0x11, 3, 0, 0, 0x24, 10, 0x03, /* istype Ref after native queue transfer. */
            0xd3, 0x86, Ref, 0xd7,                           /* astype Ref keeps the same live lease. */
            0x24, 9, 0x86, Ref, 0x20, 0xac, 0x11, 3, 0, 0, 0x24, 11, 0x03,
            0xd2, 0x46, Set, 0, 0x11, 3, 0, 0, 0x24, 8, 0x03,
            0xd3, 0x66, Value, 0x63, 4,
            0x62, 4, 0x66, Link, 0x24, 0, 0x24, 42, 0x61, Late,
            /* A read before replacement still returns the published snapshot. */
            0xd3, 0x66, Value, 0x66, Link, 0x24, 0, 0x66, Late, 0x24, 41, 0xac,
            0x11, 3, 0, 0, 0x24, 9, 0x03,
            0xd3, 0x62, 4, 0x61, Value, 0xd3, 0x48
        };
        append(code, queued);
    }
    else
    {
        const unsigned char created[] = {0x5d, Ref, 0x24, 77, 0x4a, Ref, 1, 0x48};
        append(code, created);
    }
    return code;
}


/* EN: Inspect and mutate the delivered value before another owner turn calls poll.
 * RU: Проверить и изменить полученное значение до следующего вызова poll у владельца. */
Bytes arrived_body(Variant variant)
{
    const unsigned char prefix[] = {
        0xd1, 0x66, Value, 0xd6,
        0x5d, TraceName, 0xd1, 0x66, Done, 0xd1, 0x66, Status
    };
    Bytes code(prefix, prefix + sizeof(prefix));
    if (variant == Graph)
    {
        const unsigned char inspect[] = {
            0xd2, 0x66, Amount,
            0xd2, 0x66, Link, 0xd2, 0x66, Alias, 0xac,
            0xd2, 0x66, Link, 0x66, Link, 0xd2, 0xac,
            0x60, Source, 0x66, Amount, 0xd2, 0x66, Queue, 0x46, Recv, 0, 0x4f, TraceName, 7,
            0xd2, 0x24, 50, 0x61, Amount
        };
        append(code, inspect);
    }
    else
    {
        const unsigned char inspect[] = {0xd2, 0x80, Ref, 0x66, Value};
        append(code, inspect);
        const unsigned char element[] = {0x66, Link, 0x24, 0, 0x66, Late};
        if (variant == Queued)
        {
            append(code, element);
        }
        const unsigned char source[] = {0x60, Source, 0x66, Amount};
        append(code, source);
        if (variant == Queued)
        {
            append(code, element);
            const unsigned char lock[] = {0x60, Gate, 0x46, Touch, 0};
            append(code, lock);
        }
        const unsigned char fields = variant == Queued ? 5 : 4;
        const unsigned char update[] = {0x4f, TraceName, fields, 0xd2, 0x24, 48, 0x61, Value};
        append(code, update);
    }
    const unsigned char next[] = {0x60, Async, 0x60, Recheck, 0x4f, Post, 1, 0x47};
    append(code, next);
    return code;
}


/* EN: Assemble a checked ABC block with a worker, completion and poll continuation.
 * RU: Собрать проверяемый ABC с потоком, обработчиком и следующим чтением poll. */
Bytes script(Variant variant)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Async", "Task", "TaskResult", "Ref", "Table", "Channel", "Mutex",
        "run", "onDone", "poll", "post", "value", "done", "status", "work", "arrived", "recheck",
        "source", "handle", "amount", "link", "alias", "queue", "send", "recv", "open", "close",
        "gate", "set", "touch", "Array", "late", "flashvm",
        "local", "worker", "payload", "/avm2-cells"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, Flashvm, 2, 1, 1, Count};
    append(abc, spaces);
    for (unsigned char i = TraceName; i < Late; ++i)
    {
        const unsigned char space = i >= Async && i <= Mutex ? 2 : 1;
        const unsigned char name[] = {0x07, space, i};
        append(abc, name);
    }
    const unsigned char key[] = {0x1b, 1}; /* MultinameL with the public namespace set. */
    append(abc, key);
    const bool closure = variant == Shared;
    const unsigned char flags = closure ? 0x02 : 0; /* NEED_ACTIVATION. */
    const unsigned char signatures[] = {4, 0, 0, 0, flags};
    append(abc, signatures);
    if (variant == Graph)
    {
        const unsigned char graph[] = {1, Table, Table, 0, 0};
        append(abc, graph);
    }
    else if (closure)
    {
        const unsigned char shared[] = {2, Ref, Ref, Channel, 0, 0};
        append(abc, shared);
    }
    else if (variant == Queued)
    {
        const unsigned char queued[] = {2, Ref, Channel, Mutex, 0, 0};
        append(abc, queued);
    }
    else
    {
        const unsigned char created[] = {0, Ref, 0, 0};
        append(abc, created);
    }
    const unsigned char script_traits = closure ? 4 : (variant == Queued ? 6 : 5);
    const unsigned char declarations[] = {
        1, 0, TaskResult, 0, 0, 0, 0, 0, 0, 0, 0,
        1, 0, script_traits, Source, 0, 1, Table, 0, Handle, 0, 2, Task, 0,
        Arrived, 1, 0, 2, Recheck, 1, 0, 3
    };
    append(abc, declarations);
    if (!closure)
    {
        const unsigned char package_method[] = {Work, 1, 0, 1};
        append(abc, package_method);
    }
    if (variant == Queued)
    {
        const unsigned char gate[] = {Gate, 0, 3, Mutex, 0};
        append(abc, gate);
    }
    abc.push_back(4);
    const unsigned char scope_depth = closure ? 2 : 1;
    const Bytes entry = initializer(variant);
    body(abc, 0, 6, 5, 0, scope_depth, &entry[0], entry.size());
    if (closure)
    {
        abc.back() = 1;
        const unsigned char captured[] = {Alias, 0, 1, Ref, 0};
        append(abc, captured);
    }
    const Bytes worker = worker_body(variant);
    body(abc, 1, 3, 5, scope_depth, scope_depth, &worker[0], worker.size());
    const Bytes arrived = arrived_body(variant);
    body(abc, 2, 9, 3, 1, 1, &arrived[0], arrived.size());
    const unsigned char member = variant == Graph ? Amount : Value;
    const unsigned char recheck[] = {0x5d, TraceName, 0x60, Handle, 0x46, Poll, 0, 0x66, Value, 0x66, member,
        0x60, Source, 0x66, Amount, 0x4f, TraceName, 2, 0x47};
    body(abc, 3, 3, 1, 1, 1, recheck, sizeof(recheck));
    return abc;
}


struct Probe
{
    FVM_Context *owner;         /* Owner of the SWF and its task handles. */
    bool native;                /* Worker must enter native code when the backend is present. */
    FVM_AsyncWorkerSetup host;  /* Original host services, inherited by the worker. */
    std::vector<std::string> lines; /* Collected only in the owner thread. */
};


/* EN: Confirm that the trace comes from a worker which actually entered the requested backend.
 * RU: Подтвердить, что trace вызван потоком, который действительно вошёл в нужный режим. */
FVM_Result observe_worker(FVM_Context *context, FVM_Object *, unsigned count, const FVM_Value *args, FVM_Value *, void *data)
{
    const Probe &probe = *static_cast<const Probe *>(data);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    if (context == probe.owner || count != 1 || args[0].type != FVM_VALUE_STRING ||
        std::strcmp(args[0].string, "worker") || fvm_execution_get_stats(context, &stats) != FVM_OK)
    {
        return FVM_ERROR;
    }
    const bool active = probe.native ? stats.native_entries == 1 && !stats.interpreter_entries :
        stats.interpreter_entries == 1 && !stats.native_entries;
    return active ? FVM_OK : FVM_ERROR;
}


/* EN: Retain the host's session setup and add a worker trace probe.
 * RU: Сохранить настройку сессии хоста и добавить проверку trace потока. */
FVM_Result install(FVM_Context *worker, void *data)
{
    const FVM_AsyncWorkerSetup &host = static_cast<Probe *>(data)->host;
    const FVM_Result ready = host.install ? host.install(worker, host.state) : FVM_OK;
    return ready == FVM_OK ? fvm_avm1_set_trace_rooted(worker, observe_worker, data, 0) : ready;
}


/* EN: Record a trace on the owner thread. RU: Записать trace в потоке владельца. */
FVM_Result observe_owner(FVM_Context *context, FVM_Object *, unsigned count, const FVM_Value *args, FVM_Value *, void *data)
{
    Probe &probe = *static_cast<Probe *>(data);
    if (context != probe.owner || count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    probe.lines.push_back(std::string(args[0].string, fvm_value_string_size(args)));
    return FVM_OK;
}


/* EN: Deliver both callbacks with owner collection between them. The second
 * callback gets the result solely through the original Task's poll method.
 * RU: Доставить оба обработчика со сборкой у владельца между ними. Второй
 * обработчик получает результат только через poll исходной задачи. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, Variant variant, bool session = false)
{
    const Bytes image = movie(script(variant), 0);
    Probe probe;
    probe.owner = 0;
    probe.native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    FVM_Object *root = 0;
    const bool ready = fvm_context_create(runtime, &probe.owner) == FVM_OK &&
        fvm_execution_set_mode(probe.owner, mode, 0) == FVM_OK &&
        fvm_load_memory(probe.owner, &image[0], image.size()) == FVM_OK &&
        fvm_standard_install(probe.owner) == FVM_OK && fvm_swf_root(probe.owner, &root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(probe.owner, observe_owner, &probe, 0) == FVM_OK;
    FVM_Result result = ready ? FVM_OK : FVM_ERROR;
#ifdef FVM_TEST_ASYNC_STYX
    if (result == FVM_OK && session)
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
    bool collected = false;
    for (unsigned int attempt = 0; result == FVM_OK && probe.lines.size() < 2 && attempt < 5000; ++attempt)
    {
        if (probe.lines.size() == 1 && !collected)
        {
            unsigned long reclaimed;
            result = fvm_gc_collect(probe.owner, &reclaimed);
            collected = result == FVM_OK;
        }
        if (result == FVM_OK)
        {
            unsigned delivered;
            result = fvm_timers_poll(probe.owner, &delivered);
        }
        fvm_port_thread_sleep_us(1000);
    }
    const char *expected = variant == Graph ? "true 0 30 true true 4 payload" :
        (variant == Shared ? "true 0 42 42" : (variant == Queued ? "true 0 42 42 false" : "true 0 77 4"));
    const char *again = variant == Graph ? "50 4" : (variant == Created ? "48 4" : "48 48");
    const bool passed = result == FVM_OK && collected && probe.lines.size() == 2 &&
        probe.lines[0] == expected && probe.lines[1] == again;
    if (!passed)
    {
        std::fprintf(stderr, "AS3 worker value variant %d mode %d returned %d and %lu trace lines\n",
            variant, mode, result, static_cast<unsigned long>(probe.lines.size()));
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
        std::printf("AS3 worker value variant %d (%s) passed in %s\n", variant,
            session ? "StyxRPC" : "local transport", probe.native ? "native AVM2 code" : "the AVM2 interpreter");
    }
    fvm_context_destroy(probe.owner);
    return passed;
}


/* EN: Write the exact paired test SWF for the DisVM harness.
 * RU: Записать SWF парного теста для запуска через DisVM. */
int emit_pair(const char *path)
{
    const Bytes image = movie(script(Paired), 0);
    FILE *file = std::fopen(path, "wb");
    if (!file)
    {
        return EXIT_FAILURE;
    }
    const bool written = std::fwrite(&image[0], 1, image.size(), file) == image.size();
    const int closed = std::fclose(file);
    return written && !closed ? EXIT_SUCCESS : EXIT_FAILURE;
}
}


/* EN: Validate both dispatch paths. RU: Проверить оба пути исполнения. */
int main(int argc, char **argv)
{
    if (argc == 3 && !std::strcmp(argv[1], "--paired-swf"))
    {
        return emit_pair(argv[2]);
    }
    if (argc != 1)
    {
        return EXIT_FAILURE;
    }
    FVM_Runtime *runtime = 0;
    FVM_Config config;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = true;
    for (Variant variant = Graph; passed && variant < Paired; variant = static_cast<Variant>(variant + 1))
    {
        passed = run(runtime, FVM_EXECUTION_INTERPRETER, variant) && run(runtime, FVM_EXECUTION_JIT, variant);
    }
#ifdef FVM_TEST_ASYNC_STYX
    passed = passed && run(runtime, FVM_EXECUTION_INTERPRETER, Shared, true) &&
        run(runtime, FVM_EXECUTION_JIT, Shared, true) && run(runtime, FVM_EXECUTION_INTERPRETER, Created, true) &&
        run(runtime, FVM_EXECUTION_JIT, Created, true);
#endif
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Confirm background collection and live AVM2 roots during one activation.
 * RU: Проверить фоновый GC и живые корни AVM2 во время одной активации.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "../ports/channel_sync.h"
#include "../src/gc/background/background.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;


/* [GC:] EN: Track an asynchronous GC notification and owner-side trace output.
 * RU: Учитывать асинхронный сигнал GC и вывод trace в потоке владельца. */
struct Probe
{
    FVM_PortSync *sync;             /* Guards awake across owner and collector. */
    bool awake;                     /* The collector finished tracing a snapshot. */
    std::vector<std::string> lines; /* Owned output checked by the owner after execution. */
};


/* [GC:] EN: Wake the test owner from the tracing lane without calling into its VM.
 * RU: Разбудить владельца из потока обхода без обращения к его VM. */
void wake(void *state)
{
    Probe &probe = *static_cast<Probe *>(state);
    fvm_port_sync_lock(probe.sync);
    probe.awake = true;
    fvm_port_sync_signal_all(probe.sync);
    fvm_port_sync_unlock(probe.sync);
}


/* [GC:] EN: Add garbage while the tables are live only in AVM2.
 * Wait for the worker's notification without actively running owner-side collection.
 * RU: Создать мусор, когда таблицы удерживаются только в AVM2.
 * Дождаться сигнала сборщика без запуска сборки у владельца. */
FVM_Result observe(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *, void *data)
{
    Probe &probe = *static_cast<Probe *>(data);
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    const std::string message(args[0].string, fvm_value_string_size(args));
    if (message == "allocate")
    {
        for (size_t i = 0; i < FVM_GC_CAPTURE_ROW_LIMIT * 2; ++i)
        {
            FVM_Object *garbage;
            const FVM_Result result = fvm_object_create(context, &garbage);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        return fvm_gc_mode(context, 100);
    }
    if (message == "await")
    {
        FVM_GCBackgroundStats stats;
        fvm_gc_background_stats(context, &stats);
        if (stats.submitted == 0 || stats.workers != 2)
        {
            unsigned long debt = 0;
            fvm_gc_pending_allocations(context, &debt);
            std::fprintf(stderr, "No worker submission while AVM2 was active (debt %lu, pending %d)\n",
                         debt, stats.pending);
            return FVM_ERROR;
        }
        fvm_port_sync_lock(probe.sync);
        for (unsigned int attempt = 0; !probe.awake && attempt < 30; ++attempt)
        {
            fvm_port_sync_wait_ms(probe.sync, 100);
        }
        const bool observed = probe.awake;
        fvm_port_sync_unlock(probe.sync);
        return observed ? FVM_OK : FVM_ERROR;
    }
    probe.lines.push_back(message);
    return FVM_OK;
}


/* [GC:] EN: Retain separate Table instances on the operand stack, in a local and
 * in a persistent script slot. Read all three after the worker wakes.
 * RU: Удержать разные Table на стеке, в регистре и слоте скрипта.
 * Прочитать все три таблицы после сигнала сборщика. */
Bytes collector_script()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "flashvm", "Table", "value", "allocate", "await", "on stack", "in local",
                           "persistent", "in domain"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char definitions[] = {
        3, 0x16, 0, 0x16, 2, 0,
        5, 0x07, 1, 1, 0x07, 2, 3, 0x07, 1, 4, 0x07, 1, 9,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 1, 4, 0, 1, 0, 0, 1
    };
    abc.insert(abc.end(), definitions, definitions + sizeof(definitions));
    const unsigned char prepare[] = {
        0xd0, 0x30,
        0x5d, 2, 0x4a, 2, 0, 0x2a, 0x2c, 7, 0x61, 3,
        0x5d, 2, 0x4a, 2, 0, 0x2a, 0x2c, 8, 0x61, 3, 0xd5,
        0x5d, 2, 0x4a, 2, 0, 0x2a, 0x2c, 10, 0x61, 3, 0x6f, 1,
        0x5d, 1, 0x2c, 5, 0x4f, 1, 1
    };
    Bytes code(prepare, prepare + sizeof(prepare));
    code.insert(code.end(), 1024, 0x02); /* Natural checkpoint polls for snapshot preparation. */
    const unsigned char await[] = {0x5d, 1, 0x2c, 6, 0x4f, 1, 1};
    code.insert(code.end(), await, await + sizeof(await));
    code.insert(code.end(), 128, 0x02); /* The owner can accept the worker result at the next poll. */
    const unsigned char read[] = {
        0x66, 3, 0x5d, 1, 0x2b, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x66, 3, 0x4f, 1, 1,
        0x5d, 1, 0x6e, 1, 0x66, 3, 0x4f, 1, 1, 0x47
    };
    code.insert(code.end(), read, read + sizeof(read));
    body(abc, 0, 4, 2, 0, 1, &code[0], code.size());
    return abc;
}


/* [GC:] EN: Run the ABC at the stage root or as nested content under mode and check the worker result.
 * RU: Запустить ABC в mode на корне либо во вложенном клипе и проверить результат фоновой сборки. */
bool exercise(FVM_Runtime *runtime, const Bytes &image, FVM_ExecutionMode mode, bool nested)
{
    Probe probe;
    probe.sync = fvm_port_sync_create();
    probe.awake = false;
    if (!probe.sync)
    {
        return false;
    }
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    const unsigned char avm1[] = {'F', 'W', 'S', 8, 18, 0, 0, 0, 8, 0, 0, 12, 1, 0, 64, 0, 0, 0};
    bool passed = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        (nested ? fvm_load_memory(context, avm1, sizeof(avm1)) : fvm_load_memory(context, &image[0], image.size())) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, observe, &probe, 0) == FVM_OK;
    if (passed && nested)
    {
        FVM_Object *child = 0;
        passed = fvm_movieclip_load_child_swf(context, root, &image[0], image.size(), "/collector.swf", &child) == FVM_OK;
    }
    if (passed)
    {
        fvm_gc_background_notify(context, wake, &probe);
        const FVM_Result result = fvm_movieclip_advance(context, root, 1);
        FVM_GCBackgroundStats stats;
        fvm_gc_background_stats(context, &stats);
        passed = result == FVM_OK && stats.completed > 0 && stats.detached >= FVM_GC_CAPTURE_ROW_LIMIT * 2 &&
            probe.lines.size() == 3 && probe.lines[0] == "on stack" && probe.lines[1] == "in local" &&
            probe.lines[2] == "in domain";
        if (!passed)
        {
            std::fprintf(stderr, "AVM2 collector mode %d returned %d, submitted %lu, committed %lu with %lu detached\n",
                         mode, result, stats.submitted, stats.completed, stats.detached);
        }
    }
    else
    {
        std::fputs("Could not prepare AVM2 garbage collection fixture\n", stderr);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    fvm_port_sync_destroy(probe.sync);
    return passed;
}
}


/* [GC:] EN: Share the runtime's worker service across interpreter and JIT cases.
 * RU: Использовать общую службу фоновых потоков VM для интерпретатора и JIT. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const Bytes image = movie(collector_script(), 0);
    const bool success = exercise(runtime, image, FVM_EXECUTION_INTERPRETER, false) &&
        exercise(runtime, image, FVM_EXECUTION_JIT, false) &&
        exercise(runtime, image, FVM_EXECUTION_INTERPRETER, true) &&
        exercise(runtime, image, FVM_EXECUTION_JIT, true);
    fvm_runtime_destroy(runtime);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}

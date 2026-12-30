/* Copyright (c) 2026 bhgv
 * [GC:] EN: Confirm background collection and live AVM2 roots during one activation.
 * RU: Проверить фоновый GC и живые корни AVM2 во время одной активации.
 */
#include "avm2_gc_probe.hpp"
#include "flashvm/execution_mode.h"
#include "../ports/monotonic_port.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace
{
using namespace avm2_test;


/* [GC:] EN: Retain separate Table instances on the operand stack, in a local and
 * in a persistent script slot. Read all three after the worker wakes.
 * RU: Удержать разные Table на стеке, в регистре и слоте скрипта.
 * Прочитать все три таблицы после сигнала сборщика. */
Bytes collector_script(bool exact)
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
    if (exact)
    {
        const unsigned char literal[] = {0x55, 0, 0x29}; /* newobject 0; pop */
        for (size_t i = 0; i < 16; ++i)
        {
            code.insert(code.end(), literal, literal + sizeof(literal));
        }
        /* decLocal_i and iftrue run a callback-free loop with the three references live. */
        code.push_back(0x25);
        u30(code, 2000);
        code.push_back(0x25);
        u30(code, 2000);
        const unsigned char loop[] = {0xc7, 0xd6, 0xc3, 2, 0xd2, 0x11, 0xf9, 0xff, 0xff};
        code.insert(code.end(), loop, loop + sizeof(loop));
    }
    else
    {
        const unsigned char await[] = {0x5d, 1, 0x2c, 6, 0x4f, 1, 1};
        code.insert(code.end(), await, await + sizeof(await));
    }
    code.insert(code.end(), 128, 0x02); /* The owner can accept the worker result at the next poll. */
    const unsigned char read[] = {
        0x66, 3, 0x5d, 1, 0x2b, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x66, 3, 0x4f, 1, 1,
        0x5d, 1, 0x6e, 1, 0x66, 3, 0x4f, 1, 1, 0x47
    };
    code.insert(code.end(), read, read + sizeof(read));
    body(abc, 0, 4, exact ? 3 : 2, 0, 1, &code[0], code.size());
    return abc;
}


/* [GC:] EN: Add dead counted strings before entering the audited guest loop,
 * then pass the trace arguments through the common observer.
 * RU: Создать недостижимые строки до входа в проверенный цикл и передать
 * параметры trace общему обработчику. */
FVM_Result observe_exact(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
                         FVM_Value *out, void *data)
{
    const char request[] = "allocate";
    if (count == 1 && args[0].type == FVM_VALUE_STRING && fvm_value_string_size(args) == sizeof(request) - 1 &&
        !std::memcmp(args[0].string, request, sizeof(request) - 1))
    {
        const unsigned short units[] = {'G', 'C', 0, 'd', 'e', 'a', 'd'};
        for (size_t i = 0; i < FVM_GC_CAPTURE_ROW_LIMIT * 8; ++i)
        {
            FVM_Value value;
            const FVM_Result status = fvm_value_string_utf16(context, units, sizeof(units) / sizeof(*units), &value);
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    return observe(context, self, count, args, out, data);
}


/* [GC:] EN: Run the ABC at the stage root or as nested content under mode and check the worker result.
 * RU: Запустить ABC в mode на корне либо во вложенном клипе и проверить результат фоновой сборки. */
bool exercise(FVM_Runtime *runtime, const Bytes &image, FVM_ExecutionMode mode, bool nested, bool exact = false)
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
        fvm_avm1_set_trace_rooted(context, exact ? observe_exact : observe, &probe, 0) == FVM_OK;
    if (passed && nested)
    {
        FVM_Object *child = 0;
        passed = fvm_movieclip_load_child_swf(context, root, &image[0], image.size(), "/collector.swf", &child) == FVM_OK;
    }
    if (passed)
    {
        if (!exact)
        {
            fvm_gc_background_notify(context, wake, &probe);
        }
        double start = 0, end = 0;
        fvm_port_monotonic_ms(&start);
        const FVM_Result result = fvm_movieclip_advance(context, root, 1);
        fvm_port_monotonic_ms(&end);
        FVM_GCBackgroundStats stats;
        fvm_gc_background_stats(context, &stats);
        passed = result == FVM_OK && stats.completed > 0 && stats.detached >= FVM_GC_CAPTURE_ROW_LIMIT * 2 &&
            probe.lines.size() == 3 && probe.lines[0] == "on stack" && probe.lines[1] == "in local" &&
            probe.lines[2] == "in domain";
        if (exact)
        {
            FVM_GCStringStats strings;
            passed = passed && stats.exact && fvm_gc_string_stats(context, &strings) == FVM_OK &&
                strings.buffers < FVM_GC_CAPTURE_ROW_LIMIT * 8;
            std::printf("AVM2 GC mode=%d %.3f ms, exact=%lu, detached=%lu, capture max=%.3f ms, commit max=%.3f ms\n",
                        mode, end - start, stats.exact, stats.detached, stats.capture.max_ms, stats.commit.max_ms);
        }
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
    if (fvm_config_init(&config) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    config.instruction_limit = 0;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const Bytes image = movie(collector_script(false), 0);
    const Bytes exact = movie(collector_script(true), 0);
    const bool success = exercise(runtime, image, FVM_EXECUTION_INTERPRETER, false) &&
        exercise(runtime, image, FVM_EXECUTION_JIT, false) &&
        exercise(runtime, image, FVM_EXECUTION_INTERPRETER, true) &&
        exercise(runtime, image, FVM_EXECUTION_JIT, true) &&
        exercise(runtime, exact, FVM_EXECUTION_INTERPRETER, false, true) &&
        exercise(runtime, exact, FVM_EXECUTION_LEGACY_JIT, false, true) &&
        exercise(runtime, exact, FVM_EXECUTION_JIT, false, true);
    fvm_runtime_destroy(runtime);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}

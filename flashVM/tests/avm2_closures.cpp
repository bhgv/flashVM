/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise SWF 9 functions, shared activation storage and native AVM2 entries.
 * RU: Проверить функции SWF 9, общее хранилище активации и входы в машинный код AVM2.
 */
#include "avm2_gc_probe.hpp"
#include "flashvm/execution_mode.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;


/* EN: Select the normal fixture or one invalid bytecode case.
 * RU: Выбрать штатный пример или один случай ошибочного байткода. */
enum Variant
{
    Valid,          /* Two calls of the factory create independent activation scopes. */
    BadScope,       /* newfunction supplies too few outer scopes. */
    BadFunction,    /* newfunction references a declared script method. */
    BadActivation,  /* newactivation lacks the method's activation flag. */
    BadCall         /* call asks for arguments absent from the operand stack. */
};


/* EN: Link a factory and a closure that increments a typed private slot.
 * RU: Связать фабрику и замыкание, увеличивающее типизированный приватный слот. */
Bytes script(Variant variant)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "factory", "n", "int", "Function", "kept", "read", "allocate", "await"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char activation_flag = variant == BadActivation ? 0 : 2;
    const unsigned char definitions[] = {
        3, 0x16, 0, 0x05, 0, 0,
        8, 0x07, 1, 1, 0x07, 1, 2, 0x07, 2, 3, 0x07, 1, 4, 0x07, 1, 5, 0x07, 1, 6, 0x07, 1, 7,
        4, 0, 0, 0, 0, 1, 5, 4, 0, activation_flag, 0, 4, 0, 0, 0, 5, 0, 0,
        0, 0, 1, 0, 3,
        2, 1, 0, 1, 6, 0, 1, 5, 0, 7, 1, 0, 3,
        4
    };
    abc.insert(abc.end(), definitions, definitions + sizeof(definitions));
    const unsigned char call_count = variant == BadCall ? 1 : 0;
    const unsigned char setup[] = {
        0xd0, 0x30,
        0xd0, 0x5d, 2, 0x24, 10, 0x4c, 2, 1, 0x6d, 1,
        0x5d, 1, 0x5d, 2, 0x24, 50, 0x46, 2, 1, 0x20, 0x41, call_count, 0x4f, 1, 1,
        0x5d, 1, 0x2c, 8, 0x4f, 1, 1
    };
    Bytes entry(setup, setup + sizeof(setup));
    entry.insert(entry.end(), 1024, 0x02); /* Poll while the stored closure is the only owner of its scope. */
    const unsigned char await[] = {0x5d, 1, 0x2c, 9, 0x4f, 1, 1};
    entry.insert(entry.end(), await, await + sizeof(await));
    entry.insert(entry.end(), 128, 0x02); /* Commit the result before dereferencing the surviving scope. */
    const unsigned char finish[] = {
        0x5d, 1, 0x5d, 6, 0x4c, 6, 0, 0x4f, 1, 1,
        0x5d, 1, 0x60, 7, 0x20, 0x41, 0, 0x20, 0x41, 0, 0x4f, 1, 1,
        0x5d, 1, 0x60, 6, 0x20, 0x41, 0, 0x4f, 1, 1, 0x47
    };
    entry.insert(entry.end(), finish, finish + sizeof(finish));
    body(abc, 0, 4, 1, 0, 1, &entry[0], entry.size());
    const unsigned char target = variant == BadFunction ? 3 : 2;
    const unsigned char factory[] = {0x57, 0x2a, 0x30, 0xd1, 0x61, 3, 0x40, target, 0x48};
    body(abc, 1, 2, 2, 1, 2, factory, sizeof(factory));
    abc.back() = 1;
    const unsigned char captured[] = {3, 0, 1, 4, 0};
    abc.insert(abc.end(), captured, captured + sizeof(captured));
    const unsigned char increment[] = {0x5d, 3, 0x2a, 0x6c, 1, 0xc0, 0x6d, 1, 0x60, 3, 0x48};
    const unsigned char outer = variant == BadScope ? 1 : 2;
    body(abc, 2, 2, 1, outer, outer, increment, sizeof(increment));
    const unsigned char read[] = {0xd0, 0x6c, 1, 0x48};
    const unsigned char read_outer = variant == BadFunction ? 2 : 1;
    body(abc, 3, 1, 1, read_outer, read_outer, read, sizeof(read));
    return abc;
}


/* EN: Run one valid movie in mode and require actual interpreter or native method entries.
 * RU: Запустить фильм в mode и проверить реальные входы в интерпретатор или машинный код. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const Bytes image = movie(script(Valid), 0);
    Probe probe;
    probe.sync = fvm_port_sync_create();
    probe.awake = false;
    if (!probe.sync)
    {
        return false;
    }
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    FVM_ExecutionStats stats;
    FVM_GCBackgroundStats gc;
    stats.struct_size = sizeof(stats);
    const bool ready = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_load_memory(context, &image[0], image.size()) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_OK && fvm_avm1_set_trace_rooted(context, observe, &probe, 0) == FVM_OK;
    FVM_Result result = FVM_ERROR;
    if (ready)
    {
        fvm_gc_background_notify(context, wake, &probe);
        result = fvm_movieclip_advance(context, root, 1);
    }
    fvm_gc_background_stats(context, &gc);
    const bool passed = result == FVM_OK && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        gc.completed && gc.detached >= FVM_GC_CAPTURE_ROW_LIMIT * 2 &&
        probe.lines.size() == 4 && probe.lines[0] == "51" && probe.lines[1] == "11" &&
        probe.lines[2] == "12" && probe.lines[3] == "13" &&
        ((mode == FVM_EXECUTION_JIT && fvm_jit_available()) ?
            stats.compiled_bodies == 4 && stats.native_entries == 8 && stats.interpreter_entries == 0 :
            stats.native_entries == 0 && stats.interpreter_entries == 8);
    if (!passed)
    {
        std::fprintf(stderr, "Closure mode %d returned %d and %lu traces. GC completed %lu, detached %lu\n", mode, result,
                     static_cast<unsigned long>(probe.lines.size()), gc.completed, gc.detached);
        for (size_t i = 0; i < probe.lines.size(); ++i)
        {
            std::fprintf(stderr, "trace: %s\n", probe.lines[i].c_str());
        }
    }
    else
    {
        std::printf("Closure mode %d entered %lu interpreted and %lu native methods with %lu GC commit(s)\n",
                    mode, stats.interpreter_entries, stats.native_entries, gc.completed);
    }
    fvm_context_destroy(context);
    fvm_port_sync_destroy(probe.sync);
    return passed;
}


/* EN: Verify that variant is rejected before the SWF replaces the active movie.
 * RU: Проверить, что variant отклоняется до замены активного фильма. */
bool reject(FVM_Runtime *runtime, Variant variant)
{
    const Bytes valid = movie(script(Valid), 0);
    const Bytes image = movie(script(variant), 0);
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FVM_Object *before = 0;
    FVM_Object *after = 0;
    const bool ready = fvm_load_memory(context, &valid[0], valid.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root(context, &before) == FVM_OK;
    const FVM_Result result = ready ? fvm_load_memory(context, &image[0], image.size()) : FVM_ERROR;
    const bool retained = fvm_swf_root(context, &after) == FVM_OK && before && before == after;
    fvm_context_destroy(context);
    if (result != FVM_INVALID_ARGUMENT || !retained)
    {
        std::fprintf(stderr, "Invalid closure fixture %d returned %d\n", variant, result);
        return false;
    }
    return true;
}
}


/* EN: Check both execution paths and load-time rejection of invalid scopes and calls.
 * RU: Проверить оба пути исполнения и отклонение неверных областей и вызовов при загрузке. */
int main()
{
    FVM_Runtime *runtime = 0;
    FVM_Config config;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool passed = run(runtime, FVM_EXECUTION_INTERPRETER) && run(runtime, FVM_EXECUTION_JIT) &&
        reject(runtime, BadScope) && reject(runtime, BadFunction) && reject(runtime, BadActivation) && reject(runtime, BadCall);
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

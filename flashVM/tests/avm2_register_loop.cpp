/* Copyright (c) 2026 bhgv
 * EN: Verify register-loop arithmetic, spill pressure, representation guards and exact work exits.
 * RU: Проверить арифметику регистрового цикла, перенос регистров в память, входные проверки и бюджет.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "../src/core/runtime.hpp"
#include <cstdio>
#include <cstring>

namespace
{
using namespace avm2_test;

const unsigned long Iterations = 30001; /* Below the signed ABC pushshort maximum. */

/* EN: Append independent encoded ABC bytes for the fixture.
 * RU: Добавить независимые байты ABC тестового фильма. */
template <size_t Size>
void append(Bytes &code, const unsigned char (&fragment)[Size])
{
    code.insert(code.end(), fragment, fragment + Size);
}

/* EN: Create one eager ABC script with overlapping live words and a backward branch.
 * RU: Собрать запускаемый ABC-сценарий с пересечением живых значений и обратным переходом. */
Bytes image(bool fractional, bool fused)
{
    const unsigned char groups[] = {
        16, 0, 46, 0, 0, 0, 0, 2, 5, 't', 'r', 'a', 'c', 'e',
        2, 0x16, 0, 1, 2, 7, 1, 1, /* The only QName is trace. */
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1 /* One method, one eager script, one body. */
    };
    Bytes abc(groups, groups + sizeof(groups));
    const unsigned char entry[] = {0xd0, 0x30, 0x25}; /* getlocal0; pushscope; pushshort */
    Bytes code(entry, entry + sizeof(entry));
    u30(code, Iterations);
    const unsigned char locals[] = {0xd5, 0x24, 1, 0x24, 31, 0xa5, 0xc1, 0xd6}; /* i=N; sum=INT32_MAX */
    append(code, locals);
    for (unsigned char slot = 3; slot <= 9; ++slot)
    {
        const unsigned char literal[] = {0x24, static_cast<unsigned char>(2 * slot - 3)};
        append(code, literal);
        if (fractional && slot == 3)
        {
            const unsigned char fraction[] = {0x24, 2, 0xa3}; /* 3 / 2 */
            append(code, fraction);
        }
        code.push_back(0x63); /* setlocal */
        code.push_back(slot);
    }
    const size_t head = code.size();
    for (unsigned char slot = 1; slot <= 9; ++slot)
    {
        code.push_back(0x62); /* getlocal */
        code.push_back(slot);
    }
    for (unsigned char slot = 2; slot <= 9; ++slot)
    {
        code.push_back(0xc5); /* add_i */
    }
    const unsigned char update[] = {0xd6, 0xc3, 1, 0xd1, 0x24, 0}; /* Store sum, reduce i, test i > 0. */
    append(code, update);
    if (fused)
    {
        code.push_back(0xaf); /* greaterthan */
    }
    const unsigned long distance = static_cast<unsigned long>(head) - (code.size() + 4);
    code.push_back(fused ? 0x11 : 0x17); /* iftrue or ifgt */
    for (unsigned int i = 0; i < 3; ++i)
    {
        code.push_back(static_cast<unsigned char>(distance >> (8 * i)));
    }
    const unsigned char report[] = {0x5d, 1, 0xd2, 0x4f, 1, 1, 0x47};
    append(code, report);
    body(abc, 0, 9, 10, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}

/* EN: Run the fixture with the requested backend and verify output, cutoff and machine entry count.
 * RU: Выполнить фильм выбранным движком и сверить вывод, границу бюджета и машинные входы. */
bool playback(const Bytes &swf, FVM_ExecutionMode mode, bool fractional, unsigned long limit,
              bool require, unsigned long &work)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    Trace output;
    const bool configured = fvm_config_init(&config) == FVM_OK;
    if (configured)
    {
        config.instruction_limit = limit;
    }
    const bool ready = configured && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    const FVM_Result result = ready ? first_frame(swf, output, context) : FVM_INVALID_ARGUMENT;
    work = ready ? context->avm1_steps : 0;
    const unsigned long native = ready ? context->execution_mode.stats.native_entries -
        context->execution_mode.abc_register_regions : 0;
    const char *expected = fractional ? "-1695608587" : "-1695548585";
    const bool output_matches = limit ? output.lines.empty() : output.lines.size() == 1 && output.lines[0] == expected;
    const bool machine_matches = mode == FVM_EXECUTION_LEGACY_JIT ? native == 1 :
        !require || native == (fractional ? 1u : 2u);
    const bool passed = result == (limit ? FVM_ERROR : FVM_OK) && (!limit || work == limit) &&
        output_matches && machine_matches;
    if (!passed)
    {
        std::fprintf(stderr, "AVM2 word loop: mode %d ready %d status %d work %lu limit %lu entries %lu\n",
            mode, ready, result, work, limit, native);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "trace %s\n", output.lines[i].c_str());
        }
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return passed;
}
}

/* EN: Check both branch forms, a failed input guard and a work-limited exit.
 * RU: Проверить обе формы перехода, отказ входной проверки и выход при исчерпании бюджета. */
int main(int argc, char **argv)
{
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-loop") == 0;
    const FVM_ExecutionMode jit = fvm_jit_available() ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
    for (unsigned int scenario = 0; scenario < 4; ++scenario)
    {
        const bool fractional = scenario == 2;
        const unsigned long limit = scenario == 3 ? 73 : 0;
        const Bytes swf = image(fractional, scenario == 1);
        unsigned long interp = 0, legacy = 0, native = 0;
        if (!playback(swf, FVM_EXECUTION_INTERPRETER, fractional, limit, false, interp) ||
            (jit == FVM_EXECUTION_JIT && (!playback(swf, FVM_EXECUTION_LEGACY_JIT, fractional, limit, false, legacy) ||
              interp != legacy)) ||
            !playback(swf, jit, fractional, limit, require, native) || interp != native)
        {
            std::fprintf(stderr, "AVM2 word loop case %u: interpreted %lu, legacy %lu, default JIT %lu instructions\n",
                scenario, interp, legacy, native);
            return 1;
        }
    }
    std::puts("PASS AVM2 Int32 register loops, spilling, guard fallback and exact work limits");
    return 0;
}

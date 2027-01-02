/* Copyright (c) 2026 bhgv
 * EN: Check native AVM2 basic blocks, variable instruction counts and a budget exit.
 * RU: Проверить базовые блоки AVM2, переменное число команд и выход по бюджету.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "../ports/monotonic_port.h"
#include "../src/core/runtime.hpp"
#include "../src/avm2/register_jit/register_checkpoint.hpp"
#include <algorithm>
#include <cstdio>
#include <limits>
#include <stdint.h>

namespace
{
using namespace avm2_test;

const FVM_ExecutionMode Modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};
const unsigned long BenchmarkIterations = 30001;
const size_t SampleCount = 24;
enum Scenario { Integer, MixedNaN, MixedOrdered, ShiftWord, ShiftMixed, ShiftVariant, NegateMixed,
    OverwrittenHome, OverwrittenBranch, NestedLoop };

template <size_t Size>
void append(Bytes &bytes, const unsigned char (&op)[Size])
{
    bytes.insert(bytes.end(), op, op + Size);
}

/* Reserve or patch an ABC S24 relative branch. */
void patch(Bytes &code, size_t operand, size_t target)
{
    const unsigned long distance = static_cast<unsigned long>(target) - (operand + 3);
    for (size_t i = 0; i < 3; ++i)
    {
        code[operand + i] = static_cast<unsigned char>(distance >> (8 * i));
    }
}

size_t jump(Bytes &code, unsigned char opcode)
{
    code.push_back(opcode);
    const size_t operand = code.size();
    code.resize(operand + 3);
    return operand;
}

/* Alternate between two word paths. A skipped store must leave the other local intact. */
void integer(Bytes &code)
{
    const size_t head = code.size();
    const unsigned char parity[] = {0xd1, 0x24, 1, 0xa8}; /* i & 1 */
    append(code, parity);
    const size_t even = jump(code, 0x12);
    const unsigned char add[] = {0xd2, 0x24, 7, 0xc5, 0xd6}; /* sum += 7 */
    append(code, add);
    const size_t join = jump(code, 0x10);
    patch(code, even, code.size());
    const unsigned char subtract[] = {0xd2, 0x24, 2, 0xc6, 0xd6, 0xd1, 0xd7}; /* sum -= 2; saved = i */
    append(code, subtract);
    patch(code, join, code.size());
    const unsigned char decrement[] = {0xc3, 1, 0xd1};
    append(code, decrement);
    patch(code, jump(code, 0x11), head);
}

/* Exercise a top test, continue, unordered Number branch, break and unconditional back edge. */
void mixed(Bytes &code)
{
    const size_t head = code.size();
    const unsigned char test[] = {0xd1, 0x24, 1};
    append(code, test);
    const size_t done = jump(code, 0x16); /* if i <= 1 */
    const unsigned char decrement[] = {0xc3, 1, 0xd1, 0x24, 3, 0xa8}; /* --i; i & 3 */
    append(code, decrement);
    patch(code, jump(code, 0x12), head); /* continue if i is divisible by four */
    const unsigned char probe[] = {0xd3, 0x24, 1};
    append(code, probe);
    const size_t unordered = jump(code, 0x0c); /* if !(probe < 1) */
    const unsigned char subtract[] = {0xd2, 0x2f, 1, 0xa1, 0xd6}; /* sum -= 0.125 */
    append(code, subtract);
    const size_t join = jump(code, 0x10);
    patch(code, unordered, code.size());
    const unsigned char add[] = {0xd2, 0x24, 3, 0x24, 2, 0xa3, 0xa0, 0xd6}; /* sum += 1.5 */
    append(code, add);
    patch(code, join, code.size());
    const unsigned char stop[] = {0xd1, 0x24, 2};
    append(code, stop);
    const size_t leave = jump(code, 0x13);
    patch(code, jump(code, 0x10), head);
    patch(code, done, code.size());
    patch(code, leave, code.size());
}


/* EN: Check both masked shift counts and a signed result. The mixed version
 * also converts NaN to a zero shift count and returns a high unsigned word.
 * RU: Проверить маски сдвигов и знаковый результат. Смешанный вариант также
 * приводит NaN к нулевому сдвигу и возвращает большое беззнаковое слово. */
void shifts(Bytes &code, Scenario scenario)
{
    const size_t head = code.size();
    const unsigned char signed_shifts[] = {0xd1, 0x97, 0x24, 33, 0xa5, 0x24, 0xe1, 0xa6}; /* (~i << 33) >> -31 */
    append(code, signed_shifts);
    if (scenario == ShiftMixed)
    {
        const unsigned char unsigned_shift[] = {0x2f, 2, 0xa7}; /* >>> NaN (effective count zero) */
        append(code, unsigned_shift);
    }
    if (scenario == ShiftVariant)
    {
        const unsigned char varied[] = {0x24, 3, 0xa7, 0xd1, 0xa5}; /* >>> 3; << i */
        append(code, varied);
    }
    const unsigned char next[] = {0xd6, 0xc3, 1, 0xd1};
    append(code, next);
    patch(code, jump(code, 0x11), head);
}


/* EN: Wrap modulo 2^32, use an imm32 and an imm8, and keep a literal
 * shared by the multiply and the traced local. All work stays in the loop.
 * RU: Проверить переполнение по модулю 2³², imm32, imm8 и литерал,
 * общий для умножения и выводимого локального значения. */
void negate_mixed(Bytes &code)
{
    const size_t head = code.size();
    const unsigned char calculate[] = {
        0x2f, 3, 0xc4,                /* negate_i 2147483648.75 */
        0x25, 0xac, 2, 0xc5,          /* add_i 300 */
        0x24, 3, 0x2a, 0xd7, 0xc7,    /* save and multiply_i by 3 */
        0xd6, 0xc3, 1, 0xd1
    };
    append(code, calculate);
    patch(code, jump(code, 0x11), head);
}


/* EN: Keep the old value of i on the operand stack across a write to its
 * local. The loop exit must read the new value and sum must use the old one.
 * RU: Сохранить старое i на стеке операндов после записи в локальную
 * переменную. Условие выхода читает новое i, сумма использует старое. */
void overwritten_home(Bytes &code)
{
    const size_t head = code.size();
    const unsigned char calculate[] = {
        0xd1, 0xc3, 1,           /* getlocal1; declocal_i 1 */
        0xd2, 0xc5, 0xd6,        /* sum += old i */
        0xd1                    /* test new i */
    };
    append(code, calculate);
    patch(code, jump(code, 0x11), head);
}


/* EN: Update the counter before using its old value in either arm. Read
 * the updated counter again at the join and at the loop exit.
 * RU: Обновить счётчик перед использованием старого значения в каждой ветви.
 * Прочитать новый счётчик на слиянии и выходе из цикла. */
void overwritten_branch(Bytes &code)
{
    const size_t head = code.size();
    const unsigned char parity[] = {0xd1, 0x24, 1, 0xa8}; /* i & 1 */
    append(code, parity);
    const size_t even = jump(code, 0x12);
    const unsigned char add[] = {0xd1, 0xc3, 1, 0xd2, 0xc5, 0xd6}; /* --i; sum += old i */
    append(code, add);
    const size_t join = jump(code, 0x10);
    patch(code, even, code.size());
    const unsigned char subtract[] = {0xd2, 0xd1, 0xc3, 1, 0xc6, 0xd6}; /* --i; sum -= old i */
    append(code, subtract);
    patch(code, join, code.size());
    code.push_back(0xd1);
    patch(code, jump(code, 0x11), head);
}


/* EN: Add the outer counter between one and four times per iteration.
 * The loop ends before the two trace calls and has an internal back edge.
 * RU: Прибавлять внешний счётчик от одного до четырёх раз за итерацию.
 * Цикл заканчивается перед trace и содержит внутреннее обратное ребро. */
void nested_loop(Bytes &code)
{
    const size_t outer = code.size();
    const unsigned char setup[] = {0xd1, 0x24, 3, 0xa8, 0x24, 1, 0xc5, 0xd7};
    append(code, setup); /* j = (i & 3) + 1 */
    const size_t inner = code.size();
    const unsigned char visit[] = {0xd2, 0xd1, 0xc5, 0xd6, 0xc3, 3, 0xd3};
    append(code, visit); /* sum += i; --j */
    patch(code, jump(code, 0x11), inner);
    const unsigned char next[] = {0xc3, 1, 0xd1}; /* --i */
    append(code, next);
    patch(code, jump(code, 0x11), outer);
}


void number(Bytes &abc, double value)
{
    uint64_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    for (size_t i = 0; i < 8; ++i)
    {
        abc.push_back(static_cast<unsigned char>(bits >> (8 * i)));
    }
}

Bytes image(Scenario scenario, unsigned long iterations, size_t calls)
{
    const unsigned char numbers = scenario == NegateMixed ? 4 : 3;
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, numbers};
    Bytes abc(header, header + sizeof(header));
    number(abc, 0.125);
    number(abc, std::numeric_limits<double>::quiet_NaN());
    if (scenario == NegateMixed)
    {
        number(abc, 2147483648.75);
    }
    const unsigned char tables[] = {
        3, 5, 't', 'r', 'a', 'c', 'e', 5, 's', 't', 'a', 'r', 't',
        2, 0x16, 0, 1, 2, 7, 1, 1,
        2, 0, 0, 0, 0, 1, 0, 0, 0, 0, /* Two method signatures. */
        0, 0, 1, 0, 0, 2
    };
    append(abc, tables);
    const unsigned char begin[] = {0xd0, 0x30};
    Bytes entry(begin, begin + sizeof(begin));
    for (size_t i = 0; i < calls; ++i)
    {
        const unsigned char call[] = {0xd0, 0x25};
        append(entry, call);
        u30(entry, iterations);
        const unsigned char dispatch[] = {0x44, 1, 1, 0x29};
        append(entry, dispatch);
    }
    entry.push_back(0x47);
    body(abc, 0, 2, 1, 0, 1, &entry[0], entry.size());

    Bytes code(begin, begin + sizeof(begin));
    const unsigned char init[] = {0x24, static_cast<unsigned char>(scenario == Integer ? 8 : 0), 0xd6,
        static_cast<unsigned char>(scenario == MixedNaN ? 0x2f : 0x24),
        static_cast<unsigned char>(scenario == MixedNaN ? 2 : scenario == Integer ? 17 : 0), 0xd7};
    append(code, init);
    const unsigned char marker[] = {0x5d, 1, 0x2c, 2, 0x4f, 1, 1}; /* trace("start") */
    append(code, marker);
    if (scenario == Integer)
    {
        integer(code);
    }
    else if (scenario == ShiftWord || scenario == ShiftMixed || scenario == ShiftVariant)
    {
        shifts(code, scenario);
    }
    else if (scenario == NegateMixed)
    {
        negate_mixed(code);
    }
    else if (scenario == OverwrittenHome)
    {
        overwritten_home(code);
    }
    else if (scenario == OverwrittenBranch)
    {
        overwritten_branch(code);
    }
    else if (scenario == NestedLoop)
    {
        nested_loop(code);
    }
    else
    {
        mixed(code);
    }
    const unsigned char output[] = {0x5d, 1, 0xd2, 0x4f, 1, 1, 0x5d, 1,
        static_cast<unsigned char>((scenario == Integer || scenario == NegateMixed) ? 0xd3 : 0xd1), 0x4f, 1, 1, 0x47};
    append(code, output);
    body(abc, 1, 3, 4, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}

struct Result
{
    std::vector<std::string> lines;
    std::vector<double> milliseconds;
    std::vector<unsigned long> work, native;
    unsigned long total_work, total_native, work_at_start, native_at_start;
    unsigned long regions; /* Committed native forward regions in the current movie. */
    double start;
    bool started;
};

FVM_Result observe(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *data)
{
    double now;
    if (!fvm_port_monotonic_ms(&now) || argc != 1 || argv[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    Result &out = *static_cast<Result *>(data);
    const std::string line(argv[0].string, fvm_value_string_size(argv));
    if (line == "start")
    {
        out.work_at_start = context->avm1_steps;
        out.native_at_start = context->execution_mode.stats.native_entries - context->execution_mode.abc_register_regions;
        out.started = fvm_port_monotonic_ms(&out.start);
        return out.started ? FVM_OK : FVM_ERROR;
    }
    if (out.started)
    {
        out.milliseconds.push_back(now - out.start);
        out.work.push_back(context->avm1_steps - out.work_at_start);
        out.native.push_back(context->execution_mode.stats.native_entries -
            context->execution_mode.abc_register_regions - out.native_at_start);
        out.started = false;
    }
    out.lines.push_back(line);
    return FVM_OK;
}

FVM_Result play(const Bytes &swf, FVM_ExecutionMode mode, unsigned long limit, Result &out)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return FVM_ERROR;
    }
    config.instruction_limit = limit;
    const bool ready = fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK && fvm_load_memory(context, &swf[0], swf.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, observe, &out, 0) == FVM_OK;
    const FVM_Result status = ready ? fvm_movieclip_advance(context, root, 1) : FVM_INVALID_ARGUMENT;
    out.total_work = ready ? context->avm1_steps : 0;
    out.regions = ready ? context->execution_mode.abc_register_regions : 0;
    out.total_native = ready ? context->execution_mode.stats.native_entries - context->execution_mode.abc_register_regions : 0;
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return status;
}

#include "avm2_register_predicates.inc"
#include "avm2_register_comparisons.inc"


bool verify(Scenario scenario, bool require, unsigned long count, unsigned long limit,
            const char *answer, const char *preserved)
{
    const Bytes swf = image(scenario, count, 1);
    Result baseline = Result();
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        Result result = Result();
        const FVM_Result status = play(swf, Modes[i], limit, result);
        const bool same = i == 0 || (baseline.work == result.work && baseline.total_work == result.total_work);
        const bool expected = limit ? status == FVM_ERROR && result.started && result.lines.empty() &&
            result.total_work == limit && (!require || result.total_native - result.native_at_start == (i == 2 ? 1u : 0u)) :
            status == FVM_OK && result.lines.size() == 2 && result.lines[0] == answer &&
            result.lines[1] == preserved && (!require || result.native == std::vector<unsigned long>(1, i == 2 ? 1 : 0));
        if (!expected || !same)
        {
            std::fprintf(stderr, "AVM2 flow %d mode %d status %d work %lu, start %lu, limit %lu\n",
                scenario, Modes[i], status, result.total_work, result.work_at_start, limit);
            for (size_t k = 0; k < result.lines.size(); ++k)
            {
                std::fprintf(stderr, "trace %s\n", result.lines[k].c_str());
            }
            if (!result.native.empty())
            {
                std::fprintf(stderr, "native leaf entries %lu\n", result.native[0]);
            }
            return false;
        }
        if (!i)
        {
            baseline = result;
        }
    }
    return true;
}

/* EN: Check both leaves and partial progress around the first native quantum.
 * RU: Проверить переходы и частичное выполнение около первого машинного кванта. */
bool verify_nested_cutoffs(bool require)
{
    const Bytes swf = image(NestedLoop, BenchmarkIterations, 1);
    const unsigned long limits[] = {150, FVM_AVM2_REGISTER_POLL_WORK + 60,
        2 * FVM_AVM2_REGISTER_POLL_WORK + 100};
    for (size_t sample = 0; sample < sizeof(limits) / sizeof(*limits); ++sample)
    {
        Result baseline = Result();
        if (play(swf, Modes[0], limits[sample], baseline) != FVM_ERROR || baseline.total_work != limits[sample])
        {
            return false;
        }
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            Result actual = Result();
            const FVM_Result status = play(swf, Modes[mode], limits[sample], actual);
            if (status != FVM_ERROR || actual.total_work != baseline.total_work || actual.lines != baseline.lines ||
                (require && mode == 2 && actual.total_native <= actual.native_at_start))
            {
                std::fprintf(stderr, "nested loop cutoff %lu mode %d work %lu entries %lu\n",
                    limits[sample], Modes[mode], actual.total_work, actual.total_native - actual.native_at_start);
                return false;
            }
        }
    }
    return true;
}


bool benchmark(Scenario scenario, unsigned long work, const char *answer, const char *preserved)
{
    const Bytes swf = image(scenario, BenchmarkIterations, SampleCount);
    const char *names[] = {"interpreter", "legacy", "register"};
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        Result result = Result();
        if (play(swf, Modes[mode], 0, result) != FVM_OK || result.lines.size() != SampleCount * 2 ||
            result.milliseconds.size() != SampleCount || result.work != std::vector<unsigned long>(SampleCount, work) ||
            (scenario != NestedLoop && result.native != std::vector<unsigned long>(SampleCount, mode == 2 ? 1 : 0)))
        {
            return false;
        }
        for (size_t i = 0; i < SampleCount; ++i)
        {
            if (result.lines[i * 2] != answer || result.lines[i * 2 + 1] != preserved)
            {
                return false;
            }
        }
        std::sort(result.milliseconds.begin() + 1, result.milliseconds.end());
        const char *labels[] = {"Int32", "mixed", "mixed-ordered", "shift-Int32", "shift-Number",
            "shift-variant", "negate-mixed", "overwritten-home", "overwritten-branch", "nested-loop"};
        std::printf("%s %s %.3f ms work=%lu result=%s native=%lu\n", labels[scenario],
            names[mode], result.milliseconds[SampleCount / 2], work, answer, result.native.back());
    }
    return true;
}
}

int main(int argc, char **argv)
{
    const bool measure = argc == 2 && std::strcmp(argv[1], "--benchmark") == 0;
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-flow") == 0;
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-nested") == 0)
    {
        unsigned long sum = 0, visits = 0;
        for (unsigned long i = 1; i <= BenchmarkIterations; ++i)
        {
            const unsigned long inner = (i & 3) + 1;
            sum += i * inner;
            visits += inner;
        }
        char answer[32];
        std::sprintf(answer, "%lu", sum);
        return fvm_jit_available() &&
            benchmark(NestedLoop, 9 * BenchmarkIterations + 7 * visits + 3, answer, "0") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-shifts") == 0)
    {
        return fvm_jit_available() && benchmark(ShiftWord, 300013, "-2", "0") &&
            benchmark(ShiftMixed, 360015, "4294967294", "0") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-live-locals") == 0)
    {
        return fvm_jit_available() && benchmark(OverwrittenBranch, 345015, "15001", "0") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-predicates") == 0)
    {
        return fvm_jit_available() && benchmark_predicates() ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-comparisons") == 0)
    {
        return fvm_jit_available() && benchmark_comparisons() ? 0 : 1;
    }
    if (measure)
    {
        return fvm_jit_available() && benchmark(Integer, 375015, "75015", "2") &&
            benchmark(MixedNaN, 532481, "33748.5", "2") ? 0 : 1;
    }
    if (!verify_comparisons(require) || !verify_predicates() ||
        !verify(Integer, require, 1, 0, "15", "17") || !verify(Integer, require, 5, 0, "25", "2") ||
        !verify(MixedNaN, require, 5, 0, "3", "2") || !verify(MixedOrdered, require, 5, 0, "-0.25", "2") ||
        !verify(MixedNaN, require, 1, 0, "0", "1") ||
        !verify(ShiftWord, require, 5, 0, "-2", "0") ||
        !verify(ShiftMixed, require, 5, 0, "4294967294", "0") ||
        !verify(ShiftVariant, require, 5, 0, "1073741822", "0") ||
        !verify(NegateMixed, require, 5, 0, "-2147482748", "3") ||
        !verify(OverwrittenHome, require, 5, 0, "15", "0") ||
        !verify(OverwrittenBranch, require, 5, 0, "3", "0") ||
        !verify(OverwrittenBranch, require, 6, 0, "-3", "0") ||
        !verify(NestedLoop, require, 5, 0, "34", "0") || !verify_nested_cutoffs(require))
    {
        return 1;
    }
    for (unsigned long limit = 62; limit <= 88; ++limit)
    {
        if (!verify(Integer, require, BenchmarkIterations, limit, 0, 0) ||
            !verify(MixedNaN, require, BenchmarkIterations, limit, 0, 0) ||
            !verify(OverwrittenBranch, require, BenchmarkIterations, limit, 0, 0))
        {
            return 1;
        }
    }
    std::puts("PASS AVM2 register control flow, exact path work and partial-budget fallback");
    return 0;
}

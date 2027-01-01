/* Copyright (c) 2026 bhgv
 * EN: Compare forward AVM2 regions, typed Math calls, coercion and work boundaries.
 * RU: Сравнить прямые регистровые участки, вызовы Math, преобразования и границы работы.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "../ports/monotonic_port.h"
#include "../src/core/runtime.hpp"
#include <algorithm>
#include <cstdio>

namespace
{
using namespace avm2_test;
enum Scenario { Scalar, Convert, Sqrt, Pow, SignedZero, WrongArity, OtherReceiver,
    BranchTaken, BranchFallthrough, BranchSkipStore, BranchString, BranchWithoutElse,
    BranchSharedArm, BranchSignedZero, BranchSharedResult, BranchSharedNumber, BranchChain, BranchChainOther,
    RoutedTrue, RoutedFalse, RoutedOld, RoutedOldNaN, RoutedChainTrue, RoutedChainFalse, RoutedChainCross,
    RoutedChainExternal, RoutedChainConflict, RoutedChainConflictOther, RoutedChainConflictBoth,
    RoutedChainConflictNeither, RoutedChainReused,
    NestedTaken, NestedOther, NestedSkipped, NestedUndefined, NestedReused,
    NestedShared, NestedSharedSkipped, NestedExternal,
    PredicateTaken, PredicateFallthrough, PredicateNaN, PredicateNaNInverted, PredicateString };
const FVM_ExecutionMode Modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};

template <size_t Size>
void append(Bytes &bytes, const unsigned char (&op)[Size])
{
    bytes.insert(bytes.end(), op, op + Size);
}

#include "avm2_explicit_branch_chain.inc"
#include "avm2_nested_branch.inc"

Bytes program(Scenario scenario, unsigned long rounds = 0)
{
    const bool signed_zero = scenario == SignedZero || scenario == BranchSignedZero;
    const bool routed = scenario >= RoutedTrue && scenario <= RoutedOldNaN;
    const bool routed_chain = scenario >= RoutedChainTrue && scenario <= RoutedChainReused;
    const bool nested = scenario >= NestedTaken && scenario <= NestedExternal;
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 128};
    Bytes abc(pools, pools + sizeof(pools)); /* double #1 is -0. */
    const char *names[] = {"trace", "Math", "sqrt", "pow", "10", "start", ":"};
    const size_t count = sizeof(names) / sizeof(*names);
    u30(abc, count + 1);
    for (size_t i = 0; i < count; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {2, 0x16, 0, 0, 5};
    append(abc, spaces);
    for (unsigned char i = 1; i < 5; ++i)
    {
        const unsigned char name[] = {7, 1, i};
        append(abc, name);
    }
    const unsigned char tables[] = {2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 2};
    append(abc, tables);
    Bytes entry;
    const unsigned char start[] = {0xd0, 0x30}; /* global scope */
    append(entry, start);
    if (!rounds)
    {
        const unsigned char trace[] = {0x5d, 1};
        append(entry, trace);
    }
    if (signed_zero)
    {
        const unsigned char one[] = {0x24, 1};
        append(entry, one);
    }
    const unsigned char literal[] = {
        0xd0,
        static_cast<unsigned char>(signed_zero ? 0x2f :
            scenario == Convert || scenario == BranchString || scenario == PredicateString ? 0x2c : 0x24),
        static_cast<unsigned char>(signed_zero ? 1 :
            scenario == Convert || scenario == BranchString || scenario == PredicateString ? 5 :
            scenario == Sqrt ? 18 : scenario == Pow ? 2 :
            scenario == NestedExternal ? 99 :
            scenario == NestedOther || scenario == NestedReused || scenario == NestedUndefined ? 12 :
            scenario == BranchFallthrough || scenario == BranchSharedArm || scenario == BranchChainOther ||
            scenario == RoutedTrue || scenario == RoutedOld || scenario == RoutedChainTrue ||
            scenario == RoutedChainExternal || scenario == RoutedChainConflict || scenario == RoutedChainConflictBoth ||
            scenario == RoutedChainReused || scenario == NestedTaken || scenario == NestedShared ||
            scenario == PredicateFallthrough ? 11 : 10),
    };
    const unsigned char nan[] = {0xd0, 0x28};
    Bytes argument;
    if (scenario == PredicateNaN || scenario == PredicateNaNInverted)
    {
        append(argument, nan);
    }
    else
    {
        append(argument, literal);
    }
    const unsigned char call_static[] = {0x44, 1, 1}; /* callstatic method #1 with the one argument */
    append(argument, call_static);
    if (rounds)
    {
        entry.insert(entry.end(), argument.begin(), argument.end()); /* Warm once before timing. */
        const unsigned char marker[] = {0x29, 0x25};
        append(entry, marker);
        u30(entry, rounds);
        const unsigned char begin[] = {0xd5, 0x5d, 1, 0x2c, 6, 0x4f, 1, 1};
        append(entry, begin);
    }
    const size_t head = entry.size();
    entry.insert(entry.end(), argument.begin(), argument.end());
    if (rounds)
    {
        const unsigned char repeat[] = {0xd6, 0xc3, 1, 0xd1, 0x11}; /* Save result; --i; if i then head. */
        append(entry, repeat);
        const unsigned long distance = static_cast<unsigned long>(head) - (entry.size() + 3);
        for (size_t i = 0; i < 3; ++i)
        {
            entry.push_back(static_cast<unsigned char>(distance >> (8 * i)));
        }
        const unsigned char trace[] = {0x5d, 1, 0xd2};
        append(entry, trace);
    }
    if (signed_zero)
    {
        entry.push_back(0xa3); /* reciprocal preserves the sign of the kernel result */
    }
    const unsigned char finish[] = {0x4f, 1, 1, 0x47};
    append(entry, finish);
    body(abc, 0, 4, rounds ? 3 : 1, 0, 1, &entry[0], entry.size());

    Bytes code;
    if (scenario == Scalar || scenario == Convert)
    {
        const unsigned char formula[] = {0xd1, 0x24, 2, 0xa2, 0x24, 6, 0xa0, 0x24, 2, 0xa3};
        append(code, formula);
        if (rounds)
        {
            for (size_t term = 0; term < 32; ++term)
            {
                const unsigned char pair[] = {0x24, 1, 0xa0, 0x24, 1, 0xa1};
                append(code, pair);
            }
        }
        code.push_back(0x48);
    }
    else if (scenario == BranchWithoutElse || scenario == BranchSignedZero)
    {
        const unsigned char change = scenario == BranchSignedZero ? 0x92 : 0xc2;
        const unsigned char branch[] = {0xd1, 0x24, 10, 0x16, 2, 0, 0, change, 1, 0xd1, 0x48};
        append(code, branch);
    }
    else if (scenario == BranchTaken || scenario == BranchFallthrough ||
             scenario == BranchSkipStore || scenario == BranchString || scenario == BranchSharedArm)
    {
        if (scenario == BranchSharedArm)
        {
            const unsigned char external[] = {0xd1, 0x24, 10, 0x16, 13, 0, 0};
            append(code, external);
        }
        /* EN: Force one native leaf to cover both arms. Each arm alone is too short
         * for a straight-line leaf. The taken arm can also skip the store.
         * RU: Обе ветви должны попасть в один машинный участок. По отдельности
         * ветви слишком короткие. Вторая ветвь может пропустить запись. */
        const unsigned char branch[] = {0xd1, 0x24, 10, 0x16, 6, 0, 0,
            0xc2, 1, 0x10, 2, 0, 0,
            static_cast<unsigned char>(scenario == BranchSkipStore ? 0x02 : 0xc3),
            static_cast<unsigned char>(scenario == BranchSkipStore ? 0x02 : 1), 0xd1, 0x48};
        append(code, branch);
    }
    else if (scenario == BranchSharedResult)
    {
        /* EN: The incremented value stays live across both its first store and
         * a second write to the same local. The sum reads 11 and 12.
         * RU: Результат инкремента жив и после первой записи, и после
         * повторной записи в ту же локальную. Сумма читает 11 и 12. */
        const unsigned char branch[] = {0xd1, 0x24, 10, 0x17, 11, 0, 0,
            0xd1, 0x24, 1, 0xc5, 0x2a, 0xd5, 0xc2, 1, 0xd1, 0xc5, 0xd5, 0xd1, 0x48};
        append(code, branch);
    }
    else if (scenario == BranchSharedNumber)
    {
        /* EN: A division result stays live while a second write updates its
         * Number local. The sum reads the original 2.5 and the new 3.5.
         * RU: Результат деления жив после повторной записи в локальную
         * Number. В сумму попадают исходное 2.5 и новое 3.5. */
        const unsigned char branch[] = {0xd1, 0x24, 10, 0x17, 11, 0, 0,
            0xd1, 0x24, 4, 0xa3, 0x2a, 0xd5, 0x92, 1, 0xd1, 0xa0, 0xd5, 0xd1, 0x48};
        append(code, branch);
    }
    else if (scenario == BranchChain || scenario == BranchChainOther)
    {
        /* EN: Three adjacent choices pass their updated local to the next
         * predicate. Inputs 10 and 11 exercise opposite edges at every join.
         * RU: Три соседних ветвления передают изменённую локальную следующему
         * условию. Аргументы 10 и 11 проходят противоположные рёбра на каждом слиянии. */
        const unsigned char branches[] = {
            0xd1, 0x24, 10, 0x16, 6, 0, 0, 0xc2, 1, 0x10, 2, 0, 0, 0xc3, 1,
            0xd1, 0x24, 10, 0x17, 6, 0, 0, 0xc3, 1, 0x10, 4, 0, 0, 0xc2, 1, 0xc2, 1,
            0xd1, 0x24, 10, 0x17, 8, 0, 0, 0xc3, 1, 0xc3, 1, 0x10, 2, 0, 0, 0xc2, 1,
            0xd1, 0x48
        };
        append(code, branches);
    }
    else if (routed)
    {
        const bool reads_old = scenario == RoutedOld || scenario == RoutedOldNaN;
        if (scenario == RoutedOld)
        {
            const unsigned char old[] = {0x24, 21, 0xd7};
            append(code, old);
        }
        /* EN: Both arms jump to the same join. Only the chosen arm defines
         * its scratch local. The optional update reads the incoming local 3.
         * RU: Обе ветви переходят к слиянию. Только выбранная ветвь
         * присваивает свою временную локальную. Обновление читает входную локальную 3. */
        const unsigned char diamond[] = {
            0xd1, 0x24, 10, 0xaf, 0xd6, 0xd2,
            static_cast<unsigned char>(scenario == RoutedOld ? 0x12 : 0x11), 4, 0, 0,
            0x10, 8, 0, 0,
            0xc2, 1, 0xd1, 0xd7, 0x10, static_cast<unsigned char>(reads_old ? 11 : 9), 0, 0,
            0xc3, 1, 0xd1, 0x63, 4
        };
        append(code, diamond);
        if (reads_old)
        {
            const unsigned char increment[] = {0x92, 3};
            append(code, increment);
        }
        const unsigned char join[] = {
            0x10, 0, 0, 0, 0xd3, 0x2c, 7, 0xa0, 0x62, 4, 0xa0, 0x2c, 7, 0xa0, 0xd2, 0xa0, 0x48
        };
        append(code, join);
    }
    else if (routed_chain)
    {
        explicit_chain(code, scenario);
    }
    else if (nested)
    {
        nested_branch(code, scenario);
    }
    else if (scenario >= PredicateTaken)
    {
        /* EN: Make both the selected arm and the local's Boolean type visible in trace.
         * RU: Показать в trace выбранную ветвь и булев тип локальной. */
        const unsigned char branch[] = {0xd1, 0x24, 10, 0xae, 0xd6, 0xd2,
            static_cast<unsigned char>(scenario == PredicateNaNInverted ? 0x12 : 0x11), 5, 0, 0,
            0xd2, 0x2c, 5, 0xa0, 0x48, 0xd2, 0x2c, 6, 0xa0, 0x48};
        append(code, branch);
    }
    else
    {
        if (scenario == OtherReceiver)
        {
            /* Branch to the numerical fragment with a different value in the receiver slot. */
            const unsigned char shadow[] = {0x24, 7, 0x10, 2, 0, 0};
            append(code, shadow);
        }
        const unsigned char receiver[] = {0x60, 2};
        append(code, receiver);
        const unsigned char argument_value[] = {0xd1, 0x24, 2, 0xa2};
        append(code, argument_value);
        const bool pair = scenario == Pow || scenario == WrongArity;
        if (pair)
        {
            const unsigned char exponent[] = {0x24, 3};
            append(code, exponent);
        }
        const unsigned char call[] = {0x46, static_cast<unsigned char>(scenario == Pow ? 4 : 3),
            static_cast<unsigned char>(pair ? 2 : 1), 0x48};
        append(code, call);
    }
    body(abc, 1, 3, routed_chain || nested ? 9 : routed ? 5 : scenario >= PredicateTaken ? 3 : 2, 0, 0, &code[0], code.size());
    return movie(abc, 0);
}

struct Outcome
{
    FVM_Result status;
    std::vector<std::string> lines;
    unsigned long work;
    unsigned long native;
    double milliseconds;
};

/* EN: Stamp the warm interval while preserving the original fixture trace semantics.
 * RU: Замерить прогретый участок, сохраняя исходные правила записи trace. */
struct TimedTrace
{
    Trace trace;
    double start;
    double end;
};

FVM_Result observe(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
                   FVM_Value *result, void *data)
{
    TimedTrace &timed = *static_cast<TimedTrace *>(data);
    if (!fvm_port_monotonic_ms(&timed.end))
    {
        return FVM_ERROR;
    }
    const FVM_Result status = trace(context, self, count, args, result, &timed.trace);
    if (status == FVM_OK && timed.trace.lines.back() == "start")
    {
        timed.start = timed.end;
    }
    return status;
}

Outcome play(const Bytes &swf, FVM_ExecutionMode mode, unsigned long limit)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    Outcome out = Outcome();
    out.status = fvm_config_init(&config);
    if (out.status != FVM_OK)
    {
        return out;
    }
    config.instruction_limit = limit;
    out.status = fvm_runtime_create(&config, &runtime);
    if (out.status == FVM_OK)
    {
        out.status = fvm_context_create(runtime, &context);
    }
    if (out.status == FVM_OK)
    {
        out.status = fvm_execution_set_mode(context, mode, 0);
        if (out.status == FVM_OK)
        {
            TimedTrace timed = TimedTrace();
            timed.trace.image = &swf;
            out.status = fvm_load_memory(context, &swf[0], swf.size());
            if (out.status == FVM_OK)
            {
                out.status = fvm_standard_install(context);
            }
            if (out.status == FVM_OK)
            {
                out.status = fvm_swf_root(context, &timed.trace.root);
            }
            if (out.status == FVM_OK)
            {
                out.status = fvm_avm1_set_trace_rooted(context, observe, &timed, 0);
            }
            if (out.status == FVM_OK)
            {
                out.status = fvm_movieclip_advance(context, timed.trace.root, 1);
            }
            out.lines.swap(timed.trace.lines);
            out.milliseconds = timed.end - timed.start;
            out.work = context->avm1_steps;
            out.native = context->execution_mode.stats.native_entries;
        }
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return out;
}

bool check(Scenario scenario, const char *expected, bool require)
{
    const Bytes swf = program(scenario);
    const Outcome base = play(swf, FVM_EXECUTION_INTERPRETER, 0);
    const unsigned long full_work = base.work;
    const FVM_Result status = expected ? FVM_OK : scenario == OtherReceiver ? FVM_ERROR : FVM_EXCEPTION;
    const std::vector<std::string> lines = expected ? std::vector<std::string>(1, expected) : std::vector<std::string>();
    if (base.status != status || base.lines != lines)
    {
        std::fprintf(stderr, "AVM2 region %d setup: status %d, work %lu\n", scenario, base.status, full_work);
        return false;
    }
    for (unsigned long limit = 0; limit <= full_work; ++limit)
    {
        const Outcome interpreted = limit ? play(swf, Modes[0], limit) : base;
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], limit);
            /* EN: A missing join value prevents the full nested region. Its
             * two comparisons still run as native leaves. External entry takes
             * only the initial ifeq and skips both nested comparisons.
             * RU: При неопределённом значении на слиянии вместо общего участка
             * выполняются два машинных сравнения. Внешний вход исполняет
             * только начальный ifeq и обходит обе вложенные проверки. */
            const unsigned long native = mode == 2 && (scenario == RoutedChainExternal || scenario == NestedUndefined) ? 4 :
                mode == 2 && scenario != Convert && scenario != WrongArity &&
                scenario != OtherReceiver && scenario != BranchString &&
                scenario != PredicateString && scenario != RoutedOldNaN && scenario != RoutedChainCross ? 3 : 2;
            if (out.status != interpreted.status || out.work != interpreted.work || out.lines != interpreted.lines ||
                (!limit && require && out.native != native))
            {
                std::fprintf(stderr, "AVM2 region %d mode %d limit %lu: status %d/%d work %lu/%lu native %lu/%lu\n",
                    scenario, Modes[mode], limit, out.status, interpreted.status, out.work, interpreted.work, out.native, native);
                return false;
            }
        }
    }
    return true;
}

bool benchmark(Scenario scenario, const char *expected)
{
    const unsigned long rounds = 12000;
    const size_t samples = 9;
    const Bytes swf = program(scenario, rounds);
    const char *names[] = {"interpreter", "legacy", "register"};
    unsigned long work = 0;
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        std::vector<double> times;
        unsigned long native = 0;
        for (size_t i = 0; i < samples; ++i)
        {
            const Outcome out = play(swf, Modes[mode], 0);
            if (out.status != FVM_OK || out.lines.size() != 2 || out.lines[0] != "start" || out.lines[1] != expected ||
                (work && work != out.work) || !(out.milliseconds > 0) || (i && native != out.native))
            {
                std::fprintf(stderr, "AVM2 region benchmark %d mode %d status %d work %lu entries %lu\n",
                    scenario, Modes[mode], out.status, out.work, out.native);
                return false;
            }
            work = out.work;
            native = out.native;
            times.push_back(out.milliseconds);
        }
        std::sort(times.begin(), times.end());
        const char *label = scenario == Scalar ? "arithmetic" : scenario == Pow ? "Math.pow" :
            scenario == BranchTaken ? "branch-taken" : scenario == BranchFallthrough ? "branch-fallthrough" :
            scenario == BranchChain ? "branch-chain" : scenario == BranchChainOther ? "branch-chain-other" :
            scenario == RoutedTrue ? "explicit-taken" : scenario == RoutedFalse ? "explicit-fallthrough" :
            scenario == RoutedChainTrue ? "explicit-chain-taken" : scenario == RoutedChainFalse ? "explicit-chain-other" :
            scenario == RoutedChainConflict ? "conditional-write-first" :
            scenario == RoutedChainConflictOther ? "conditional-write-second" :
            scenario == NestedTaken ? "nested-taken" : scenario == NestedSkipped ? "nested-skipped" :
            scenario == PredicateTaken ? "predicate-taken" : scenario == PredicateFallthrough ?
            "predicate-fallthrough" : "predicate-nan-inverted";
        std::printf("%s %s %.3f ms, %lu calls, work=%lu native=%lu\n",
            label, names[mode], times[samples / 2], rounds, work, native);
    }
    return true;
}

#include "avm2_register_region_benchmarks.inc"
}

int main(int argc, char **argv)
{
    const int measured = run_region_benchmark(argc, argv);
    if (measured >= 0)
    {
        return measured;
    }
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-regions") == 0;
    const bool passed = check(Scalar, "13", require) && check(Convert, "13", require) &&
        check(Sqrt, "6", require) && check(Pow, "64", require) &&
        check(SignedZero, "-Infinity", require) && check(WrongArity, 0, require) &&
        check(OtherReceiver, 0, require) && check(BranchTaken, "9", require) &&
        check(BranchFallthrough, "12", require) && check(BranchSkipStore, "10", require) &&
        check(BranchString, "9", require) && check(BranchWithoutElse, "10", require) &&
        check(BranchSharedArm, "12", require) && check(BranchSignedZero, "-Infinity", require) &&
        check(BranchSharedResult, "23", require) && check(BranchSharedNumber, "6", require) &&
        check(BranchChain, "6", require) && check(BranchChainOther, "15", require) &&
        check(RoutedTrue, "12:undefined:true", require) && check(RoutedFalse, "undefined:9:false", require) &&
        check(RoutedOld, "22:10:true", require) && check(RoutedOldNaN, "NaN:9:false", require) &&
        check(RoutedChainTrue, "12:undefined:13:undefined:true:false", require) &&
        check(RoutedChainFalse, "undefined:9:undefined:8:false:true", require) &&
        check(RoutedChainCross, "undefined:9:10:undefined:false:false", require) &&
        check(RoutedChainExternal, "12:undefined:13:undefined:true:false", require) &&
        check(RoutedChainConflict, "12:undefined:13:undefined:true:false", require) &&
        check(RoutedChainConflictOther, "8:9:undefined:undefined:false:true", require) &&
        check(RoutedChainConflictBoth, "11:undefined:undefined:undefined:true:true", require) &&
        check(RoutedChainConflictNeither, "start:9:10:undefined:false:false", require) &&
        check(RoutedChainReused, "12:undefined:13:undefined:false:undefined", require) &&
        check(NestedTaken, "12:undefined:12:true:true", require) &&
        check(NestedOther, "undefined:11:11:true:false", require) &&
        check(NestedSkipped, "undefined:undefined:9:false:start", require) &&
        check(NestedUndefined, "undefined:11:undefined:true:false", require) &&
        check(NestedReused, "undefined:11:11:false:start", require) &&
        check(NestedShared, "12:undefined:12:true:true:12", require) &&
        check(NestedSharedSkipped, "undefined:undefined:9:false:start:undefined", require) &&
        check(NestedExternal, "undefined:undefined:99:undefined:start", require) &&
        check(PredicateTaken, "truestart", require) && check(PredicateFallthrough, "false10", require) &&
        check(PredicateNaN, "false10", require) && check(PredicateNaNInverted, "falsestart", require) &&
        check(PredicateString, "truestart", require);
    if (passed)
    {
        std::puts("PASS AVM2 forward register regions, typed Math, exact work and fallback");
    }
    return passed ? 0 : 1;
}

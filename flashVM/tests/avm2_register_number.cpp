/* Copyright (c) 2026 bhgv
 * EN: Check mixed Number/Int32 register loops and benchmark warmed AVM2 backends.
 * RU: Проверить смешанные регистровые циклы Number/Int32 и измерить прогретые режимы AVM2.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "../ports/monotonic_port.h"
#include "../src/core/runtime.hpp"
#include <algorithm>
#include <cstdio>
#include <limits>
#include <stdint.h>

namespace
{
using namespace avm2_test;

enum Scenario
{
    WordLoop, NumberLoop, WidePositive, WideNegative, UnsignedFraction, NegativeFraction,
    InfinityWord, NanWord, UnorderedExit, UnorderedRepeat, SignedZero, NonnumericBound, NumberSpill,
    FractionalCounter
};

enum DoubleConstant
{
    Eighth = 1, NegativeZero, Wide, MinusWide, UFraction, NFraction, Infinite, NotANumber
};

const unsigned long BenchmarkIterations = 30001; /* Within the signed ABC pushshort range. */
const unsigned int BenchmarkCalls = 24;          /* First invocation warms the method and acts as a cold sample. */

/* EN: Append literal oracle bytecode. / RU: Добавить байты независимого тестового байткода. */
template <size_t Size>
void append(Bytes &bytes, const unsigned char (&code)[Size])
{
    bytes.insert(bytes.end(), code, code + Size);
}

/* EN: Append a Binary64 constant in the ABC pool's byte order.
 * RU: Добавить константу binary64 в порядке байтов пула ABC. */
void constant(Bytes &abc, double value)
{
    uint64_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    for (unsigned int i = 0; i < 8; ++i)
    {
        abc.push_back(static_cast<unsigned char>(bits >> (i * 8)));
    }
}

/* EN: Emit a measured scalar method. Every call starts with freshly initialized locals.
 * RU: Выпустить измеряемый скалярный метод. Каждый вызов заново инициализирует локальные значения. */
Bytes method(Scenario scenario, bool measure)
{
    const unsigned char setup[] = {0xd0, 0x30, 0x24, 0, 0xd6}; /* Scope and accumulator. */
    Bytes code(setup, setup + sizeof(setup));
    if (measure)
    {
        const unsigned char marker[] = {0x5d, 1, 0x2c, 2, 0x4f, 1, 1}; /* trace("start") */
        append(code, marker);
    }
    if (scenario == NonnumericBound)
    {
        const unsigned char bound[] = {0x2c, 3, 0xd7}; /* Invariant string "0". */
        append(code, bound);
    }
    else if (scenario >= UnorderedExit && scenario <= UnorderedRepeat)
    {
        const unsigned char bound[] = {0x2f, NotANumber, 0xd7};
        append(code, bound);
    }
    else if (scenario == SignedZero)
    {
        const unsigned char zero[] = {0x2f, NegativeZero, 0xd7};
        append(code, zero);
    }
    else if (scenario == NumberSpill)
    {
        for (unsigned char slot = 3; slot <= 12; ++slot)
        {
            const unsigned char value[] = {0x2f, Eighth, 0x63, slot};
            append(code, value);
        }
    }
    else if (scenario == FractionalCounter)
    {
        const unsigned char counter[] = {0xd1, 0x2f, Eighth, 0xa0, 0xd5}; /* First guard sees N + 0.125. */
        append(code, counter);
    }
    const size_t head = code.size();
    if (scenario == WordLoop)
    {
        const unsigned char update[] = {0xd2, 0x24, 1, 0xc5, 0xd6}; /* acc += 1 as Int32. */
        append(code, update);
    }
    else if (scenario == NumberSpill)
    {
        for (unsigned char slot = 2; slot <= 12; ++slot)
        {
            const unsigned char local[] = {0x62, slot};
            append(code, local);
        }
        for (unsigned int i = 0; i < 10; ++i)
        {
            code.push_back(0xa0); /* Add eleven simultaneously live Number operands. */
        }
        const unsigned char scale[] = {0x24, 2, 0xa2, 0x24, 4, 0xa3, 0xd6}; /* acc = sum * 2 / 4 */
        append(code, scale);
    }
    else
    {
        const unsigned char update[] = {0xd2, 0x2f, Eighth, 0xa0, 0xd6}; /* acc += 0.125. */
        append(code, update);
    }
    if (scenario >= WidePositive && scenario <= NanWord)
    {
        const unsigned char source[] = {Wide, MinusWide, UFraction, NFraction, Infinite, NotANumber};
        const unsigned char convert[] = {0x2f, source[scenario - WidePositive], 0x2a, 0x73, 0xd7,
            0x74, 0x63, 4}; /* Save Int32 and UInt32 conversions of the same Number. */
        append(code, convert);
    }
    if (scenario == SignedZero)
    {
        const unsigned char preserve[] = {0xd3, 0x90, 0x90, 0xd7}; /* Negate twice and commit the sign bit. */
        append(code, preserve);
    }
    unsigned char branch = 0x17; /* ifgt */
    if (scenario == UnorderedExit || scenario == UnorderedRepeat)
    {
        const unsigned char comparison[] = {0xd3, 0x24, 0, 0xd7, 0x24, 1, 0xad}; /* Test old probe < 1. */
        append(code, comparison);
        branch = scenario == UnorderedExit ? 0x11 : 0x12; /* iftrue / iffalse */
    }
    else
    {
        const unsigned char counter[] = {0xc3, 1, 0xd1}; /* --i as Int32; getlocal1. */
        append(code, counter);
        if (scenario == NonnumericBound)
        {
            code.push_back(0xd3);
        }
        else
        {
            const unsigned char zero[] = {0x24, 0};
            append(code, zero);
        }
    }
    const unsigned long distance = static_cast<unsigned long>(head) - (code.size() + 4);
    code.push_back(branch);
    for (unsigned int i = 0; i < 3; ++i)
    {
        code.push_back(static_cast<unsigned char>(distance >> (8 * i)));
    }
    const unsigned char result[] = {0x5d, 1, 0xd2, 0x4f, 1, 1};
    append(code, result);
    if (scenario >= WidePositive && scenario <= NanWord)
    {
        const unsigned char reports[] = {0x5d, 1, 0xd3, 0x4f, 1, 1, 0x5d, 1, 0x62, 4, 0x4f, 1, 1};
        append(code, reports);
    }
    else if (scenario == SignedZero)
    {
        const unsigned char report[] = {0x5d, 1, 0x24, 1, 0xd3, 0xa3, 0x4f, 1, 1}; /* trace(1 / -0) */
        append(code, report);
    }
    code.push_back(0x47);
    return code;
}

/* EN: Package two methods in one script to measure warm invocations of a single compiled method.
 * RU: Уложить два метода в один сценарий для прогретых вызовов одного скомпилированного метода. */
Bytes image(Scenario scenario, bool measure)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 9};
    Bytes abc(header, header + sizeof(header));
    const double numbers[] = {0.125, -0.0, 18446744073709555712.0, -18446744073709555712.0,
        4294967295.75, -1.75, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()};
    for (size_t i = 0; i < sizeof(numbers) / sizeof(*numbers); ++i)
    {
        constant(abc, numbers[i]);
    }
    const unsigned char groups[] = {
        4, 5, 't', 'r', 'a', 'c', 'e', 5, 's', 't', 'a', 'r', 't', 1, '0',
        2, 0x16, 0, 1, 2, 7, 1, 1,
        2, 0, 0, 0, 0, 1, 0, 0, 0, 0, /* Two signatures. */
        0, 0, 1, 0, 0, 2 /* One script, two bodies. */
    };
    append(abc, groups);
    const unsigned char begin[] = {0xd0, 0x30};
    Bytes entry(begin, begin + sizeof(begin));
    const unsigned int count = measure ? BenchmarkCalls : 1;
    for (unsigned int i = 0; i < count; ++i)
    {
        const unsigned char call[] = {0xd0, 0x25};
        append(entry, call);
        u30(entry, measure ? BenchmarkIterations : 5);
        const unsigned char dispatch[] = {0x44, 1, 1, 0x29}; /* CallStatic and discard undefined. */
        append(entry, dispatch);
    }
    entry.push_back(0x47);
    body(abc, 0, 2, 1, 0, 1, &entry[0], entry.size());
    const Bytes code = method(scenario, measure);
    body(abc, 1, scenario == NumberSpill ? 11 : 4, scenario == NumberSpill ? 13 : 5, 0, 1,
         &code[0], code.size());
    return movie(abc, 0);
}

/* EN: Collect observable trace output, timings and work per measured invocation.
 * RU: Собрать наблюдаемый вывод, время и число команд каждого измеренного вызова. */
struct Observation
{
    std::vector<std::string> lines;
    std::vector<double> samples;
    std::vector<unsigned long> work;
    double started;
    unsigned long start_work;
    bool measuring;
    bool active;
};

/* EN: Time the guest loop between trace markers without a native helper inside the loop.
 * RU: Измерить гостевой цикл между метками без вызовов нативных обработчиков внутри цикла. */
FVM_Result observe(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *,
                   void *data)
{
    Observation &observation = *static_cast<Observation *>(data);
    double now = 0;
    if (observation.measuring && !fvm_port_monotonic_ms(&now))
    {
        return FVM_ERROR;
    }
    if (argc != 1 || argv[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    const std::string text(argv[0].string, fvm_value_string_size(argv));
    if (observation.measuring && text == "start")
    {
        observation.start_work = context->avm1_steps;
        if (!fvm_port_monotonic_ms(&observation.started))
        {
            return FVM_ERROR;
        }
        observation.active = true;
    }
    else
    {
        if (observation.active)
        {
            observation.samples.push_back(now - observation.started);
            observation.work.push_back(context->avm1_steps - observation.start_work);
            observation.active = false;
        }
        observation.lines.push_back(text);
    }
    return FVM_OK;
}

/* EN: Play one fixture in the selected backend and record the real machine entries.
 * RU: Воспроизвести один тест выбранным движком и записать фактические машинные входы. */
FVM_Result playback(const Bytes &swf, FVM_ExecutionMode mode, unsigned long limit, Observation &observation,
                    unsigned long &work, unsigned long &entries)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    const bool configured = fvm_config_init(&config) == FVM_OK;
    if (configured)
    {
        config.instruction_limit = limit;
    }
    const bool ready = configured && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK && fvm_load_memory(context, &swf[0], swf.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, observe, &observation, 0) == FVM_OK;
    const FVM_Result result = ready ? fvm_movieclip_advance(context, root, 1) : FVM_INVALID_ARGUMENT;
    work = ready ? context->avm1_steps : 0;
    entries = ready ? context->execution_mode.stats.native_entries - context->execution_mode.abc_register_regions : 0;
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return result;
}

/* EN: Compare expected traces and exact work in the interpreter and both JIT modes.
 * RU: Сравнить ожидаемый вывод и точный учёт команд в интерпретаторе и обоих режимах JIT. */
bool verify(Scenario scenario, bool require, unsigned long limit)
{
    const Bytes swf = image(scenario, false);
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};
    unsigned long expected_work = 0;
    for (unsigned int i = 0; i < sizeof(modes) / sizeof(*modes); ++i)
    {
        Observation observation = Observation();
        unsigned long work, native;
        const FVM_Result result = playback(swf, modes[i], limit, observation, work, native);
        const char *expected = scenario == WordLoop ? "5" : scenario == NumberSpill ? "1.2109375" :
            scenario == UnorderedExit ? "0.125" : scenario == UnorderedRepeat ? "0.25" : "0.625";
        const std::vector<std::string> &lines = observation.lines;
        bool correct = limit ? lines.empty() : !lines.empty() && lines[0] == expected;
        if (!limit && scenario >= WidePositive && scenario <= NanWord)
        {
            const char *signed_words[] = {"4096", "-4096", "-1", "-1", "0", "0"};
            const char *unsigned_words[] = {"4096", "4294963200", "4294967295", "4294967295", "0", "0"};
            correct = correct && lines.size() == 3 && lines[1] == signed_words[scenario - WidePositive] &&
                lines[2] == unsigned_words[scenario - WidePositive];
        }
        if (!limit && scenario == SignedZero)
        {
            correct = correct && lines.size() == 2 && lines[1] == "-Infinity";
        }
        const bool entries = !require || native == (i == 0 ? 0u : i == 1 || scenario == NonnumericBound ? 2u : 3u);
        if (result != (limit ? FVM_ERROR : FVM_OK) || !correct || !entries ||
            (i && expected_work != work) || (limit && work != limit))
        {
            std::fprintf(stderr, "AVM2 Number case %d, mode %d, status %d, work %lu, entries %lu\n",
                scenario, modes[i], result, work, native);
            for (size_t line = 0; line < lines.size(); ++line)
            {
                std::fprintf(stderr, "trace %s\n", lines[line].c_str());
            }
            return false;
        }
        expected_work = work;
    }
    return true;
}

/* EN: Report warmed elapsed-time medians with exact guest-work and result parity.
 * RU: Вывести медианы задержки после прогрева при одинаковой работе и результате. */
bool benchmark(Scenario scenario)
{
    const Bytes swf = image(scenario, true);
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};
    const char *mode_names[] = {"interpreter", "legacy", "register"};
    Observation baseline;
    for (unsigned int i = 0; i < sizeof(modes) / sizeof(*modes); ++i)
    {
        Observation observation = Observation();
        observation.measuring = true;
        unsigned long work, native;
        if (playback(swf, modes[i], 0, observation, work, native) != FVM_OK ||
            observation.samples.size() != BenchmarkCalls || observation.work.size() != BenchmarkCalls ||
            (i && (baseline.lines != observation.lines || baseline.work != observation.work)))
        {
            return false;
        }
        if (!i)
        {
            baseline = observation;
        }
        std::sort(observation.samples.begin() + 1, observation.samples.end());
        const char *type = scenario == WordLoop ? "Int32" : scenario == NumberSpill ? "Number-spill" : "Number";
        std::printf("%s %s %.3f ms work=%lu result=%s native=%lu\n", type,
            mode_names[i], observation.samples[BenchmarkCalls / 2], observation.work.back(),
            observation.lines.back().c_str(), native);
    }
    return true;
}
}

/* EN: Run scalar regressions or the requested three-backend timing comparison.
 * RU: Запустить скалярные регрессии либо запрошенное сравнение трёх режимов. */
int main(int argc, char **argv)
{
    const bool measure = argc == 2 && std::strcmp(argv[1], "--benchmark") == 0;
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-number") == 0;
    if (measure)
    {
        return fvm_jit_available() && benchmark(WordLoop) && benchmark(NumberLoop) && benchmark(NumberSpill) ? 0 : 1;
    }
    for (int scenario = WordLoop; scenario <= FractionalCounter; ++scenario)
    {
        if (!verify(static_cast<Scenario>(scenario), require, 0))
        {
            return 1;
        }
    }
    if (!verify(NumberLoop, require, 41))
    {
        return 1;
    }
    std::puts("PASS AVM2 mixed Number/Int32 loops, word conversions, NaN branches and exact work");
    return 0;
}

/* Copyright (c) 2026 bhgv
 * EN: Exercise typed instance fields and changing virtual callees in one live AVM2 method.
 * RU: Проверить типизированные поля и смену виртуального метода в одном сеансе AVM2.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "../ports/monotonic_port.h"
#include <algorithm>
#include "../src/core/runtime.hpp"
#include <cstdio>
#include <cstring>

namespace
{
using namespace avm2_test;

enum Access { Named, Positional, Mixed, Aliased, Distinct };
const unsigned long BenchmarkIterations = 30001;
const size_t BenchmarkCalls = 24;
const FVM_ExecutionMode Modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};

enum Name
{
    ObjectName = 1, Counter, OverrideCounter, InheritedCounter, TraceName, Run, Scale, Total, Delta, Wrapped,
    NumberName, IntName, UIntName
};

enum Method
{
    ScriptInit, CounterStatic, CounterInit, OverrideStatic, OverrideInit, InheritedStatic, InheritedInit,
    CounterScale, OverrideScale, CounterRun, MethodCount
};


/* EN: Append literal ABC tables and instructions independent of the source compiler.
 * RU: Добавить байтовые таблицы и команды ABC независимо от компилятора исходников. */
template <size_t Size>
void append(Bytes &bytes, const unsigned char (&part)[Size])
{
    bytes.insert(bytes.end(), part, part + Size);
}


/* EN: Append the branch from the current byte offset to the loop header.
 * RU: Добавить переход из текущей позиции байткода к заголовку цикла. */
void repeat(Bytes &code, size_t head)
{
    const unsigned long distance = static_cast<unsigned long>(head) - (code.size() + 4);
    code.push_back(0x11); /* iftrue */
    for (unsigned int i = 0; i < 3; ++i)
    {
        code.push_back(static_cast<unsigned char>(distance >> (8 * i)));
    }
}


/* EN: Update the three numeric fields, optionally reading the same fields by slot number.
 * RU: Обновить три числовых поля, при необходимости читая их также по номеру слота. */
Bytes loop(Access access, bool branching)
{
    const bool positional = access == Positional;
    const bool mixed = access == Mixed;
    const unsigned char get = positional ? 0x6c : 0x66;
    const unsigned char set = positional ? 0x6d : 0x61;
    const unsigned char total = positional ? 1 : Total;
    const unsigned char delta = positional ? 2 : Delta;
    const unsigned char wrapped = positional ? 3 : Wrapped;
    const unsigned char init[] = {
        0xd0, 0x24, 3, 0x24, 2, 0xa3, set, total,    /* total = 1.5 */
        0xd0, 0x24, 0xf9, 0x24, 4, 0xa3, set, delta, /* delta = int(-1.75) */
        0xd0, 0x24, 0xf5, 0x24, 4, 0xa3, set, wrapped /* wrapped = uint(-2.75) */
    };
    const unsigned char marker[] = {0x5d, TraceName, 0x2c, UIntName + 1, 0x4f, TraceName, 1};
    Bytes code;
    if (access == Distinct)
    {
        const unsigned char other[] = {0xd2, 0x24, 0, 0x61, Total};
        append(code, other); /* Materialize the separate receiver's slot before the measured loop. */
    }
    append(code, marker);
    append(code, init);
    const size_t head = code.size();
    const unsigned char update[] = {0xd0, 0x2a, get, total, 0xd0, 0x24, 1, 0x46, Scale, 1, 0xa0, set, total};
    if (branching)
    {
        const unsigned char even[] = {0xd1, 0x24, 1, 0xa8, 0x12, sizeof(update), 0, 0}; /* Skip even i. */
        append(code, even);
    }
    append(code, update);
    const unsigned char step[] = {
        0xd0, 0x2a, static_cast<unsigned char>(mixed ? 0x6c : get),
        static_cast<unsigned char>(mixed ? 2 : delta),
        0x24, 3, 0x24, 2, 0xa3, 0xa1, set, delta,
        0xd0, 0x2a, get, wrapped, 0x24, 3, 0x24, 2, 0xa3, 0xa0,
        static_cast<unsigned char>(mixed ? 0x6d : set),
        static_cast<unsigned char>(mixed ? 3 : wrapped),
    };
    append(code, step);
    if (access >= Aliased)
    {
        const unsigned char alias[] = {0xd2, 0xd0, 0x66, Total, 0x24, 1, 0xa0, 0x61, Total};
        append(code, alias); /* other.total = this.total + 1 */
    }
    const unsigned char counter[] = {0xc3, 1, 0xd1};
    append(code, counter);
    repeat(code, head);
    const unsigned char report[] = {
        0x5d, TraceName, 0xd0, get, total, 0x4f, TraceName, 1,
        0x5d, TraceName, 0xd0, get, delta, 0x4f, TraceName, 1,
        0x5d, TraceName, 0xd0, get, wrapped, 0x4f, TraceName, 1
    };
    append(code, report);
    if (access >= Aliased)
    {
        const unsigned char other[] = {0x5d, TraceName, 0xd2, 0x66, Total, 0x4f, TraceName, 1};
        append(code, other);
    }
    code.push_back(0x47);
    return code;
}


/* EN: Emit an eager script with one base class, one override and one unchanged inherited method.
 * RU: Собрать сценарий с базовым классом, переопределением и обычным наследником. */
Bytes image(Access access, bool measure, bool branching)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"Object", "Counter", "OverrideCounter", "InheritedCounter", "trace", "run", "scale",
        "total", "delta", "wrapped", "Number", "int", "uint", "start"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char namespaces[] = {2, 0x16, 0, 1, UIntName + 1};
    append(abc, namespaces);
    for (unsigned char i = ObjectName; i <= UIntName; ++i)
    {
        const unsigned char qname[] = {0x07, 1, i};
        append(abc, qname);
    }
    u30(abc, MethodCount);
    for (unsigned int i = ScriptInit; i <= InheritedInit; ++i)
    {
        const unsigned char signature[] = {0, 0, 0, 0};
        append(abc, signature);
    }
    const unsigned char typed[] = {
        1, NumberName, NumberName, 0, 0, 1, NumberName, NumberName, 0, 0
    };
    append(abc, typed);
    const unsigned char run[] = {1, 0, IntName, 0, 0};
    const unsigned char aliased_run[] = {2, 0, IntName, Counter, 0, 0};
    if (access >= Aliased)
    {
        append(abc, aliased_run);
    }
    else
    {
        append(abc, run);
    }
    const unsigned char traits[] = {
        0, 3, /* Metadata count and instance count. / Число метаданных и классов. */
        Counter, ObjectName, 1, 0, CounterInit, 5,
        Total, 0, 1, NumberName, 0,
        Delta, 0, 2, IntName, 0,
        Wrapped, 0, 3, UIntName, 0,
        Scale, 1, 0, CounterScale,
        Run, 1, 0, CounterRun,
        OverrideCounter, Counter, 1, 0, OverrideInit, 1, Scale, 0x21, 0, OverrideScale,
        InheritedCounter, Counter, 1, 0, InheritedInit, 0,
        CounterStatic, 0, OverrideStatic, 0, InheritedStatic, 0,
        1, ScriptInit, 3, Counter, 4, 1, 0, OverrideCounter, 4, 2, 1, InheritedCounter, 4, 3, 2,
        MethodCount
    };
    append(abc, traits);
    const unsigned char create[] = {
        0xd0, 0x30, 0xd0, 0x60, ObjectName, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, Counter,
        0xd0, 0x60, ObjectName, 0x30, 0x60, Counter, 0x2a, 0x30, 0x58, 1, 0x1d, 0x1d, 0x68, OverrideCounter,
        0xd0, 0x60, ObjectName, 0x30, 0x60, Counter, 0x2a, 0x30, 0x58, 2, 0x1d, 0x1d, 0x68, InheritedCounter
    };
    Bytes entry(create, create + sizeof(create));
    const unsigned char sequence[] = {Counter, OverrideCounter, InheritedCounter, Counter, OverrideCounter};
    const size_t count = measure ? BenchmarkCalls : access >= Aliased ? 1 : sizeof(sequence);
    for (size_t i = 0; i < count; ++i)
    {
        const unsigned char invoke[] = {0x60, measure ? static_cast<unsigned char>(Counter) : sequence[i], 0x42, 0};
        append(entry, invoke);
        if (access == Aliased)
        {
            entry.push_back(0x2a); /* Keep this instance as the second argument. */
        }
        entry.push_back(0x25);
        u30(entry, measure ? BenchmarkIterations : 5);
        if (access == Aliased)
        {
            entry.push_back(0x2b); /* swap */
        }
        if (access == Distinct)
        {
            const unsigned char other[] = {0x60, Counter, 0x42, 0};
            append(entry, other);
        }
        const unsigned char call[] = {0x4f, Run, static_cast<unsigned char>(access >= Aliased ? 2 : 1)};
        append(entry, call);
    }
    entry.push_back(0x47);
    body(abc, ScriptInit, 3, 1, 0, 3, &entry[0], entry.size());
    const unsigned char empty[] = {0x47};
    const unsigned char initialize[] = {0xd0, 0x49, 0, 0x47};
    body(abc, CounterStatic, 0, 1, 2, 2, empty, sizeof(empty));
    body(abc, CounterInit, 1, 1, 3, 3, initialize, sizeof(initialize));
    body(abc, OverrideStatic, 0, 1, 3, 3, empty, sizeof(empty));
    body(abc, OverrideInit, 1, 1, 4, 4, initialize, sizeof(initialize));
    body(abc, InheritedStatic, 0, 1, 3, 3, empty, sizeof(empty));
    body(abc, InheritedInit, 1, 1, 4, 4, initialize, sizeof(initialize));
    const unsigned char base[] = {0xd1, 0x24, 2, 0xa3, 0x48}; /* n / 2 */
    const unsigned char scoped[] = {0xd0, 0x30, 0xd1, 0x24, 2, 0xa3, 0x48};
    const unsigned char override[] = {0xd1, 0x24, 2, 0xa2, 0x48}; /* 2n */
    if (access == Mixed)
    {
        body(abc, CounterScale, 2, 2, 3, 4, scoped, sizeof(scoped));
    }
    else
    {
        body(abc, CounterScale, 2, 2, 3, 3, base, sizeof(base));
    }
    body(abc, OverrideScale, 2, 2, 4, 4, override, sizeof(override));
    const Bytes code = loop(access, branching);
    body(abc, CounterRun, 4, access >= Aliased ? 3 : 2, 3, 3, &code[0], code.size());
    return movie(abc, 0);
}


struct Observation
{
    std::vector<std::string> lines;
    std::vector<double> samples;
    std::vector<unsigned long> work, entries;
    double started;
    unsigned long start_work, start_entries;
    bool active;
};

/* Capture the loop boundary and the first result before the other field reports. */
FVM_Result observe(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *,
                   void *data)
{
    Observation &observation = *static_cast<Observation *>(data);
    double now;
    if (!fvm_port_monotonic_ms(&now) || argc != 1 || argv[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    const std::string text(argv[0].string, fvm_value_string_size(argv));
    if (text == "start")
    {
        observation.start_work = context->avm1_steps;
        observation.start_entries = context->execution_mode.stats.native_entries - context->execution_mode.abc_register_regions;
        observation.active = fvm_port_monotonic_ms(&observation.started);
        return observation.active ? FVM_OK : FVM_ERROR;
    }
    if (observation.active)
    {
        observation.samples.push_back(now - observation.started);
        observation.work.push_back(context->avm1_steps - observation.start_work);
        observation.entries.push_back(context->execution_mode.stats.native_entries -
            context->execution_mode.abc_register_regions - observation.start_entries);
        observation.active = false;
    }
    observation.lines.push_back(text);
    return FVM_OK;
}

FVM_Result playback(const Bytes &swf, FVM_ExecutionMode mode, unsigned long limit, Observation &observation,
                    unsigned long &work)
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

bool verify(Access access, bool require, unsigned long limit, bool branching = false)
{
    const Bytes swf = image(access, false, branching);
    const char *expected[] = {"4", "-6", "3", "11.5", "-6", "3", "4", "-6", "3", "4", "-6", "3", "11.5", "-6", "3"};
    const char *conditional[] = {"3", "-6", "3", "7.5", "-6", "3", "3", "-6", "3", "3", "-6", "3", "7.5", "-6", "3"};
    const char *const *sequence = branching ? conditional : expected;
    const char *aliased[] = {"9", "-6", "3", "9"};
    const char *distinct[] = {"4", "-6", "3", "5"};
    Observation baseline;
    unsigned long baseline_work = 0;
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        Observation observed = Observation();
        unsigned long work;
        const FVM_Result status = playback(swf, Modes[mode], limit, observed, work);
        bool correct = limit ? observed.lines.empty() && observed.active && work == limit :
            access == Aliased ? observed.lines == std::vector<std::string>(aliased, aliased + 4) :
            access == Distinct ? observed.lines == std::vector<std::string>(distinct, distinct + 4) :
            observed.lines == std::vector<std::string>(sequence, sequence + 15);
        correct = correct && (mode == 0 || (baseline.work == observed.work && baseline_work == work));
        if (require && !limit && mode == 2)
        {
            const unsigned long fallback = branching ? 3 : 5;
            const unsigned long legacy_iteration_fallback[] = {1, fallback, fallback, 1, fallback};
            correct = correct && (access >= Aliased ? observed.entries.size() == 1 &&
                observed.entries[0] == (access == Aliased ? 5u : 1u) :
                observed.entries == std::vector<unsigned long>(legacy_iteration_fallback, legacy_iteration_fallback + 5));
        }
        if (!correct || status != (limit ? FVM_ERROR : FVM_OK))
        {
            std::fprintf(stderr, "AVM2 field case %d, mode %d, status %d, guest work %lu\n",
                access, Modes[mode], status, work);
            for (size_t i = 0; i < observed.lines.size(); ++i)
            {
                std::fprintf(stderr, "trace %s\n", observed.lines[i].c_str());
            }
            for (size_t i = 0; i < observed.entries.size(); ++i)
            {
                std::fprintf(stderr, "native %lu work %lu\n", observed.entries[i], observed.work[i]);
            }
            return false;
        }
        if (!mode)
        {
            baseline = observed;
            baseline_work = work;
        }
    }
    return true;
}

bool benchmark(Access access, bool branching = false)
{
    const Bytes swf = image(access, true, branching);
    const unsigned long expected_work = branching ? 870054 : 930050;
    const unsigned long calls = branching ? (BenchmarkIterations + 1) / 2 : BenchmarkIterations;
    const char *answer = branching ? "7502" : "15002";
    const char *names[] = {"interpreter", "legacy", "register"};
    Observation baseline;
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        Observation observation = Observation();
        unsigned long work;
        if (playback(swf, Modes[mode], 0, observation, work) != FVM_OK ||
            observation.samples.size() != BenchmarkCalls || observation.lines.size() != BenchmarkCalls * 3 ||
            observation.work != std::vector<unsigned long>(BenchmarkCalls, expected_work) ||
            observation.entries != std::vector<unsigned long>(BenchmarkCalls,
                mode == 0 ? 0 : mode == 1 ? calls : 1) ||
            (mode && (baseline.lines != observation.lines || baseline.work != observation.work)))
        {
            return false;
        }
        for (size_t i = 0; i < BenchmarkCalls; ++i)
        {
            if (observation.lines[3 * i] != answer)
            {
                return false;
            }
        }
        if (!mode)
        {
            baseline = observation;
        }
        std::sort(observation.samples.begin() + 1, observation.samples.end());
        std::printf("%s %s %.3f ms work=%lu result=%s native=%lu\n",
            branching ? "named-branch" : access == Named ? "named" : "positional", names[mode],
            observation.samples[BenchmarkCalls / 2], observation.work.back(), observation.lines.front().c_str(),
            observation.entries.back());
    }
    return true;
}
}

int main(int argc, char **argv)
{
    const bool measure = argc == 2 && std::strcmp(argv[1], "--benchmark") == 0;
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-objects") == 0;
    if (measure)
    {
        return fvm_jit_available() && benchmark(Positional) && benchmark(Named) && benchmark(Named, true) ? 0 : 1;
    }
    for (int access = Named; access <= Distinct; ++access)
    {
        if (!verify(static_cast<Access>(access), require, 0))
        {
            return 1;
        }
    }
    if (!verify(Named, require, 120) || !verify(Named, require, 0, true) || !verify(Named, require, 120, true))
    {
        return 1;
    }
    std::puts("PASS AVM2 typed fields, virtual dispatch, receiver alias and exact guest work");
    return 0;
}

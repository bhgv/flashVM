/* Copyright (c) 2026 bhgv
 * EN: Build AVM2 classes with numeric fields, inherited traits and virtual calls.
 * RU: Собрать классы AVM2 с числовыми полями, наследованием и виртуальными вызовами.
 */
#ifndef FVM_TEST_AVM2_REGISTER_OBJECT_FIXTURE_HPP
#define FVM_TEST_AVM2_REGISTER_OBJECT_FIXTURE_HPP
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

enum Access { Named, Positional, Mixed, Aliased, Distinct, FieldCall, VoidCall, Forward, DisplaySlots,
    FieldBranchKeep, FieldBranchWrite };
const size_t MemberCalls = 9;
const unsigned long MemberIterations = 4097;
const unsigned long FieldBranches = 64;         /* Distinct forward branches in each warm method call. */
const unsigned long BenchmarkIterations = 30001;
const size_t BenchmarkCalls = 24;
const FVM_ExecutionMode Modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};

enum Name
{
    ObjectName = 1, Counter, OverrideCounter, InheritedCounter, TraceName, Run, Scale, Total, Delta, Wrapped,
    NumberName, IntName, UIntName, VoidName, SpriteName,
    StartText = VoidName + 1, SpriteText, DisplayText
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


/* EN: The caller passes a second receiver in these cases.
 * RU: В этих сценариях вызывающий метод передаёт второго получателя. */
bool two_receivers(Access access)
{
    return access == Aliased || access == Distinct;
}


/* EN: Identify a forward field branch in a method without a back edge.
 * RU: Определить прямое ветвление с полями в методе без обратного перехода. */
bool field_branch(Access access)
{
    return access == FieldBranchKeep || access == FieldBranchWrite;
}


/* EN: Update the three numeric fields, optionally reading the same fields by slot number.
 * RU: Обновить три числовых поля, при необходимости читая их также по номеру слота. */
Bytes loop(Access access, bool branching, size_t field_branches)
{
    const bool positional = access == Positional || access == DisplaySlots;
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
    const unsigned char marker[] = {0x5d, TraceName, 0x2c, StartText, 0x4f, TraceName, 1};
    Bytes code;
    if (access == Distinct)
    {
        const unsigned char other[] = {0xd2, 0x24, 0, 0x61, Total};
        append(code, other); /* Materialize the separate receiver's slot before the measured loop. */
    }
    const bool forward = access == Forward || field_branch(access);
    if (!forward)
    {
        append(code, marker);
    }
    append(code, init);
    if (forward)
    {
        append(code, marker);
    }
    const size_t head = code.size();
    const unsigned char update[] = {0xd0, 0x2a, get, total, 0xd0, 0x24, 1, 0x46, Scale, 1, 0xa0, set, total};
    const size_t action = code.size();
    if (branching)
    {
        const unsigned char even[] = {0xd1, 0x24, 1, 0xa8, 0x12, 0, 0, 0}; /* Skip even i. */
        append(code, even);
    }
    const size_t start = code.size();
    if (field_branch(access))
    {
        /* EN: The skipped arm must not change the Number field. The other test
         * reads by slot and writes through the same public name.
         * RU: Пропущенная ветвь не меняет поле Number. Другой тест читает
         * значение по номеру слота и пишет в него по открытому имени. */
        const unsigned char branch[] = {0xd0, 0x6c, 1, 0x24,
            static_cast<unsigned char>(access == FieldBranchKeep ? 2 : 0), 0x16, 9, 0, 0,
            0xd0, 0x2a, 0x6c, 1, 0x24, 2, 0xa0, 0x61, Total};
        for (size_t i = 0; i < field_branches; ++i)
        {
            append(code, branch);
        }
    }
    else if (access == FieldCall)
    {
        const unsigned char value[] = {0xd0, 0xd0, 0x24, 1, 0x46, Scale, 1, 0x61, Total};
        append(code, value); /* this.total = this.scale(1), which updated this.total. */
    }
    else if (access == VoidCall)
    {
        const unsigned char effect[] = {0xd0, 0x24, 1, 0x4f, Scale, 1};
        append(code, effect);
    }
    else if (access == DisplaySlots)
    {
        const unsigned char positional_add[] = {0xd0, 0x2a, 0x6c, 1, 0x24, 1, 0x24, 2, 0xa3, 0xa0, 0x6d, 1};
        append(code, positional_add);
    }
    else if (access == Forward)
    {
        const unsigned char statement[] = {0xd0, 0x2a, 0x66, Total, 0x24, 2, 0xa2, 0x61, Total};
        append(code, statement);
    }
    else
    {
        append(code, update);
    }
    if (branching)
    {
        const size_t distance = code.size() - start;
        for (size_t byte = 0; byte < 3; ++byte)
        {
            code[action + 5 + byte] = static_cast<unsigned char>(distance >> (8 * byte));
        }
    }
    const unsigned char step[] = {
        0xd0, 0x2a, static_cast<unsigned char>(mixed ? 0x6c : get),
        static_cast<unsigned char>(mixed ? 2 : delta),
        0x24, 3, 0x24, 2, 0xa3, 0xa1, set, delta,
        0xd0, 0x2a, get, wrapped, 0x24, 3, 0x24, 2, 0xa3, 0xa0,
        static_cast<unsigned char>(mixed ? 0x6d : set),
        static_cast<unsigned char>(mixed ? 3 : wrapped),
    };
    if (!field_branch(access))
    {
        append(code, step);
    }
    if (two_receivers(access))
    {
        const unsigned char alias[] = {0xd2, 0xd0, 0x66, Total, 0x24, 1, 0xa0, 0x61, Total};
        append(code, alias); /* other.total = this.total + 1 */
    }
    const unsigned char counter[] = {0xc3, 1, 0xd1};
    append(code, counter);
    if (forward)
    {
        code.resize(code.size() - sizeof(counter));
    }
    else
    {
        repeat(code, head);
    }
    const unsigned char report[] = {
        0x5d, TraceName, 0xd0, get, total, 0x4f, TraceName, 1,
        0x5d, TraceName, 0xd0, get, delta, 0x4f, TraceName, 1,
        0x5d, TraceName, 0xd0, get, wrapped, 0x4f, TraceName, 1
    };
    append(code, report);
    if (two_receivers(access))
    {
        const unsigned char other[] = {0x5d, TraceName, 0xd2, 0x66, Total, 0x4f, TraceName, 1};
        append(code, other);
    }
    code.push_back(0x47);
    return code;
}


/* EN: Emit an eager script with one base class, one override and one unchanged inherited method.
 * RU: Собрать сценарий с базовым классом, переопределением и обычным наследником. */
Bytes image(Access access, bool measure, bool branching, bool member_benchmark = false, size_t field_branches = 0)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"Object", "Counter", "OverrideCounter", "InheritedCounter", "trace", "run", "scale",
        "total", "delta", "wrapped", "Number", "int", "uint", "void", "start", "Sprite", "flash.display"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char namespaces[] = {3, 0x16, 0, 0x16, DisplayText, 1, SpriteName + 1};
    append(abc, namespaces);
    for (unsigned char i = ObjectName; i <= VoidName; ++i)
    {
        const unsigned char qname[] = {0x07, 1, i};
        append(abc, qname);
    }
    const unsigned char sprite[] = {0x07, 2, SpriteText};
    append(abc, sprite);
    const unsigned char base_name = access == DisplaySlots ? SpriteName : ObjectName;
    u30(abc, MethodCount);
    for (unsigned int i = ScriptInit; i <= InheritedInit; ++i)
    {
        const unsigned char signature[] = {0, 0, 0, 0};
        append(abc, signature);
    }
    const unsigned char result = access == VoidCall ? VoidName : NumberName;
    const unsigned char typed[] = {1, result, NumberName, 0, 0, 1, result, NumberName, 0, 0};
    append(abc, typed);
    const unsigned char run[] = {1, 0, IntName, 0, 0};
    const unsigned char aliased_run[] = {2, 0, IntName, Counter, 0, 0};
    if (two_receivers(access))
    {
        append(abc, aliased_run);
    }
    else
    {
        append(abc, run);
    }
    const unsigned char traits[] = {
        0, 3, /* Metadata count and instance count. / Число метаданных и классов. */
        Counter, base_name, 1, 0, CounterInit, 5,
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
        0xd0, 0x30, 0xd0, 0x60, base_name, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, Counter,
        0xd0, 0x60, base_name, 0x30, 0x60, Counter, 0x2a, 0x30, 0x58, 1, 0x1d, 0x1d, 0x68, OverrideCounter,
        0xd0, 0x60, base_name, 0x30, 0x60, Counter, 0x2a, 0x30, 0x58, 2, 0x1d, 0x1d, 0x68, InheritedCounter
    };
    Bytes entry(create, create + sizeof(create));
    const unsigned char sequence[] = {Counter, OverrideCounter, InheritedCounter, Counter, OverrideCounter};
    const size_t count = measure ? (member_benchmark ? MemberCalls : BenchmarkCalls) : two_receivers(access) ? 1 : sizeof(sequence);
    for (size_t i = 0; i < count; ++i)
    {
        const unsigned char receiver = member_benchmark && access == Named ? InheritedCounter :
            measure ? Counter : static_cast<Name>(sequence[i]);
        const unsigned char invoke[] = {0x60, receiver, 0x42, 0};
        append(entry, invoke);
        if (access == Aliased)
        {
            entry.push_back(0x2a); /* Keep this instance as the second argument. */
        }
        entry.push_back(0x25);
        u30(entry, measure ? (member_benchmark ? MemberIterations : BenchmarkIterations) : 5);
        if (access == Aliased)
        {
            entry.push_back(0x2b); /* swap */
        }
        if (access == Distinct)
        {
            const unsigned char other[] = {0x60, Counter, 0x42, 0};
            append(entry, other);
        }
        const unsigned char call[] = {0x4f, Run, static_cast<unsigned char>(two_receivers(access) ? 2 : 1)};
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
    if (access == FieldCall || access == VoidCall)
    {
        for (size_t callee = CounterScale; callee <= OverrideScale; ++callee)
        {
            const unsigned char op = callee == CounterScale ? 0xa3 : 0xa2;
            const unsigned char mutate[] = {0xd0, 0x30, 0xd0, 0x2a, 0x66, Total,
                0xd1, 0x24, 2, op, 0xa0, 0x61, Total};
            Bytes update(mutate, mutate + sizeof(mutate));
            if (access == FieldCall)
            {
                const unsigned char value[] = {0xd0, 0x6c, 1, 0x48}; /* Same field via its slot. */
                append(update, value);
            }
            else
            {
                update.push_back(0x47);
            }
            const unsigned int outer = callee == CounterScale ? 3 : 4;
            body(abc, callee, 4, 2, outer, outer + 1, &update[0], update.size());
        }
    }
    else if (access == Mixed)
    {
        body(abc, CounterScale, 2, 2, 3, 4, scoped, sizeof(scoped));
    }
    else
    {
        body(abc, CounterScale, 2, 2, 3, 3, base, sizeof(base));
    }
    if (access != FieldCall && access != VoidCall)
    {
        body(abc, OverrideScale, 2, 2, 4, 4, override, sizeof(override));
    }
    const size_t branches = field_branches ? field_branches : measure ? FieldBranches : 2;
    const Bytes code = loop(access, branching, branches);
    body(abc, CounterRun, 4, two_receivers(access) ? 3 : 2, 3, 3, &code[0], code.size());
    return movie(abc, 0);
}


struct Observation
{
    std::vector<std::string> lines;
    std::vector<double> samples;
    std::vector<unsigned long> work, entries, regions;
    double started;
    unsigned long start_work, start_entries, start_regions;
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
        observation.start_regions = context->execution_mode.abc_register_regions;
        observation.active = fvm_port_monotonic_ms(&observation.started);
        return observation.active ? FVM_OK : FVM_ERROR;
    }
    if (observation.active)
    {
        observation.samples.push_back(now - observation.started);
        observation.work.push_back(context->avm1_steps - observation.start_work);
        observation.entries.push_back(context->execution_mode.stats.native_entries -
            context->execution_mode.abc_register_regions - observation.start_entries);
        observation.regions.push_back(context->execution_mode.abc_register_regions - observation.start_regions);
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

}
#endif

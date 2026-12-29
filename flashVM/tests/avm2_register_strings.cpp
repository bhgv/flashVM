/* Copyright (c) 2026 bhgv
 * EN: Check rooted string operations, AVM2 work parity and native ASCII loops.
 * RU: Проверить строковые операции, точный учёт AVM2 и машинные циклы ASCII.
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
const FVM_ExecutionMode Modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};

template <size_t Size>
void append(Bytes &bytes, const unsigned char (&op)[Size])
{
    bytes.insert(bytes.end(), op, op + Size);
}

void binary64(Bytes &bytes, double number)
{
    uint64_t bits;
    std::memcpy(&bits, &number, sizeof(bits));
    for (size_t i = 0; i < sizeof(bits); ++i)
    {
        bytes.push_back(static_cast<unsigned char>(bits >> (i * 8)));
    }
}

/* EN: Sum every UTF-16 code unit. The loop bound reads String.length.
 * RU: Сложить коды всех единиц UTF-16. Граница цикла читает String.length. */
void scan(Bytes &code)
{
    const unsigned char initialize[] = {0x24, 0, 0xd6, 0x24, 0, 0xd7};
    append(code, initialize);
    const size_t head = code.size();
    const unsigned char iteration[] = {
        0xd2, 0xd1, 0xd3, 0x46, 2, 1, 0xa0, 0xd6, /* sum += s.charCodeAt(i) */
        0xc2, 3, 0xd3, 0xd1, 0x66, 3, 0x15         /* ++i; if i < s.length */
    };
    append(code, iteration);
    const unsigned long distance = static_cast<unsigned long>(head) - (code.size() + 3);
    for (size_t i = 0; i < 3; ++i)
    {
        code.push_back(static_cast<unsigned char>(distance >> (8 * i)));
    }
    const unsigned char output[] = {0xd2, 0x48};
    append(code, output);
}

Bytes program(const std::string &text, bool scanning, double index, size_t repetitions = 0)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 2};
    Bytes abc(pools, pools + sizeof(pools));
    binary64(abc, index);
    const unsigned char names[] = {6};
    append(abc, names);
    string(abc, "trace");
    string(abc, "charCodeAt");
    string(abc, "length");
    u30(abc, static_cast<unsigned long>(text.size()));
    abc.insert(abc.end(), text.begin(), text.end());
    string(abc, "start");
    const unsigned char declarations[] = {
        2, 0x16, 0, 0, 4, 7, 1, 1, 7, 1, 2, 7, 1, 3,
        2, 0, 0, 0, 0, 1, 0, 0, 0, 0, /* Two signatures with one total formal. */
        0, 0, 1, 0, 0, 2
    };
    append(abc, declarations);
    const unsigned char setup[] = {0xd0, 0x30};
    Bytes entry(setup, setup + sizeof(setup));
    const unsigned char call[] = {0xd0, 0x2c, 4, 0x44, 1, 1};
    if (repetitions)
    {
        append(entry, call);
        const unsigned char timing[] = {0x29, 0x5d, 1, 0x2c, 5, 0x4f, 1, 1};
        append(entry, timing);
        for (size_t i = 1; i < repetitions; ++i)
        {
            append(entry, call);
            entry.push_back(0x29);
        }
    }
    const unsigned char trace[] = {0x5d, 1};
    const unsigned char done[] = {0x4f, 1, 1, 0x47};
    append(entry, trace);
    append(entry, call);
    append(entry, done);
    body(abc, 0, 3, 1, 0, 1, &entry[0], entry.size());

    Bytes code;
    if (scanning)
    {
        scan(code);
    }
    else
    {
        const unsigned char at[] = {0xd1, 0x2f, 1, 0x46, 2, 1, 0x48};
        append(code, at);
    }
    body(abc, 1, 3, scanning ? 4 : 2, 0, 0, &code[0], code.size());
    return movie(abc, 0);
}

struct Outcome
{
    FVM_Result status;
    unsigned long work, native, regions;
    double start, end;
    std::vector<std::string> lines;
};

FVM_Result observe(FVM_Context *, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *, void *data)
{
    Outcome &out = *static_cast<Outcome *>(data);
    double now = 0;
    if (count != 1 || args[0].type != FVM_VALUE_STRING || !fvm_port_monotonic_ms(&now))
    {
        return FVM_ERROR;
    }
    out.lines.push_back(std::string(args[0].string, fvm_value_string_size(args)));
    if (out.lines.back() == "start")
    {
        out.start = now;
    }
    else
    {
        out.end = now;
    }
    return FVM_OK;
}

Outcome play(const Bytes &swf, FVM_ExecutionMode mode, unsigned long limit)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    Outcome out = Outcome();
    out.status = FVM_ERROR;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return out;
    }
    config.instruction_limit = limit;
    if (fvm_runtime_create(&config, &runtime) == FVM_OK && fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK && fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_load_memory(context, &swf[0], swf.size()) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_OK && fvm_avm1_set_trace_rooted(context, observe, &out, 0) == FVM_OK)
    {
        out.status = fvm_movieclip_advance(context, root, 1);
        out.work = context->avm1_steps;
        out.native = context->execution_mode.stats.native_entries;
        out.regions = context->execution_mode.abc_register_regions;
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return out;
}

bool check(const std::string &text, bool scanning, double index, const char *expected, bool ascii, bool require)
{
    const Bytes swf = program(text, scanning, index);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, expected))
    {
        std::fprintf(stderr, "AVM2 string fixture returned %d and %s (wanted %s)\n", base.status,
            base.lines.empty() ? "" : base.lines[0].c_str(), expected);
        return false;
    }
    for (unsigned long limit = 0; limit <= base.work; ++limit)
    {
        const Outcome interpreted = limit ? play(swf, Modes[0], limit) : base;
        if (limit && (interpreted.work != limit || interpreted.status != (limit < base.work ? FVM_ERROR : FVM_OK)))
        {
            std::fprintf(stderr, "AVM2 string interpreter limit %lu status %d work %lu\n",
                limit, interpreted.status, interpreted.work);
            return false;
        }
        for (size_t i = 1; i < sizeof(Modes) / sizeof(*Modes); ++i)
        {
            const Outcome out = play(swf, Modes[i], limit);
            const unsigned long loops = i == 2 && ascii && scanning ? 1 : 0;
            const bool entries = !require || limit || (out.native - out.regions == 2 + loops &&
                ((out.regions != 0) == (i == 2 && ascii && !scanning)));
            if (out.status != interpreted.status || out.work != interpreted.work || out.lines != interpreted.lines || !entries)
            {
                std::fprintf(stderr, "AVM2 string mode %d limit %lu status %d/%d work %lu/%lu native %lu regions %lu\n",
                    Modes[i], limit, out.status, interpreted.status, out.work, interpreted.work, out.native, out.regions);
                return false;
            }
        }
    }
    return true;
}

bool benchmark()
{
    const std::string text(4096, 'a');
    const size_t scans = 8;
    const Bytes swf = program(text, true, 0, scans);
    const char *names[] = {"interpreter", "legacy", "register"};
    unsigned long work = 0;
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        std::vector<double> times;
        for (size_t sample = 0; sample < 7; ++sample)
        {
            const Outcome out = play(swf, Modes[i], 0);
            if (out.status != FVM_OK || out.lines.size() != 2 || out.lines[0] != "start" || out.lines[1] != "397312" ||
                (work && work != out.work) || !(out.end > out.start))
            {
                return false;
            }
            work = out.work;
            times.push_back(out.end - out.start);
        }
        std::sort(times.begin(), times.end());
        std::printf("String scan %s %.3f ms, %lu bytes, %lu scans, %lu work\n",
            names[i], times[times.size() / 2], static_cast<unsigned long>(text.size()),
            static_cast<unsigned long>(scans), work);
    }
    return true;
}
}

int main(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--benchmark") == 0)
    {
        return benchmark() ? 0 : 1;
    }
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-strings") == 0;
    const std::string ascii("A\0c", 3);
    const std::string unicode("A\0\xd0\xaf\xf0\x9f\x99\x82", 8);
    const std::string cached = std::string(100, 'x') + unicode;
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const bool passed = check(ascii, true, 0, "164", true, require) &&
        check(unicode, true, 0, "113391", false, require) &&
        check(ascii, false, 1.75, "0", true, require) && check(ascii, false, -0.0, "65", true, require) &&
        check(ascii, false, -0.5, "NaN", true, require) && check(ascii, false, 3, "NaN", true, require) &&
        check(ascii, false, inf, "NaN", true, require) && check(ascii, false, nan, "NaN", true, require) &&
        check(unicode, false, 2, "1071", false, require) &&
        check(unicode, false, 3, "55357", false, require) && check(unicode, false, 4, "56898", false, require) &&
        check(cached, false, 103, "55357", false, require);
    if (passed)
    {
        std::puts("PASS AVM2 string loops, ASCII and UTF-16 semantics and exact guest work");
    }
    return passed ? 0 : 1;
}

/* Copyright (c) 2026 bhgv
 * EN: Compare typed Dictionary reads in real AVM2 methods across all three engines.
 * RU: Сравнить чтение типизированных ключей Dictionary методами AVM2 в трёх режимах.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "../ports/monotonic_port.h"
#include "../src/core/runtime.hpp"
#include <algorithm>
#include <cstdio>

namespace
{
using namespace avm2_test;
const FVM_ExecutionMode Modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};
enum Case { Text, Identity, Number, Literal, Changing, LastMiss, LastString, FirstString,
            Missing, OtherValue, OtherReceiver, WriteBeforeRead };


/* EN: Append one ABC sequence op to bytes. / RU: Добавить последовательность ABC op к bytes. */
template <size_t Size>
void append(Bytes &bytes, const unsigned char (&op)[Size])
{
    bytes.insert(bytes.end(), op, op + Size);
}


/* EN: Close a counted loop in code with the tested bound and a back edge to head.
 * RU: Замкнуть цикл в code с границей bound и переходом в head. */
void repeat(Bytes &code, size_t head, unsigned long bound)
{
    code.push_back(0x25);
    u30(code, bound);
    code.push_back(0x15);
    const unsigned long distance = static_cast<unsigned long>(head) - (code.size() + 3);
    for (size_t i = 0; i < 3; ++i)
    {
        code.push_back(static_cast<unsigned char>(distance >> (8 * i)));
    }
}


/* EN: Populate count numeric keys, then read the selected key in a second method.
 * When rounds is nonzero, warm once before tracing the timed repetitions.
 * RU: Заполнить count числовых ключей и читать выбранный ключ во втором методе.
 * При ненулевом rounds выполнить один прогрев до замеряемых повторений. */
Bytes program(Case which, unsigned long count, unsigned long rounds)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 0, 6};
    Bytes abc(pools, pools + sizeof(pools));
    string(abc, "trace");
    string(abc, "Dictionary");
    string(abc, "flash.utils");
    string(abc, "key");
    string(abc, "start");
    const unsigned char tables[] = {
        3, 0x16, 0, 0x16, 3, 2, 1, 1,
        4, 7, 1, 1, 7, 2, 2, 0x1b, 1,
        2, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0,
        0, 0, 1, 0, 0, 2
    };
    append(abc, tables);
    const unsigned char scope[] = {0xd0, 0x30};
    Bytes entry(scope, scope + sizeof(scope));
    const unsigned char dictionary[] = {0x60, 2, 0x42, 0};
    const unsigned char plain[] = {0x55, 0};
    if (which == OtherReceiver)
    {
        append(entry, plain);
    }
    else
    {
        append(entry, dictionary);
    }
    const unsigned char init[] = {0xd5, 0x24, 0, 0xd7};
    append(entry, init);
    const size_t head = entry.size();
    const unsigned char fill[] = {0xd1, 0xd3, 0xd3, 0x61, 3, 0xc2, 3, 0xd3};
    append(entry, fill);
    repeat(entry, head, count);
    if (which == LastMiss)
    {
        const unsigned char remove[] = {0xd1, 0x24, 2, 0x6a, 3, 0x29};
        append(entry, remove);
    }
    if (which == LastString || which == FirstString)
    {
        const unsigned char overwrite[] = {0xd1, 0x24, static_cast<unsigned char>(which == FirstString ? 0 : 2),
            0x2c, 4, 0x61, 3};
        append(entry, overwrite);
    }
    if (which == Identity)
    {
        append(entry, plain);
    }
    else if (which == Number)
    {
        entry.push_back(0xd3);
    }
    else
    {
        const unsigned char text[] = {0x2c, 4};
        append(entry, text);
    }
    entry.push_back(0xd6);
    if (which != Missing)
    {
        const unsigned char put[] = {0xd1, 0xd2, static_cast<unsigned char>(which == OtherValue ? 0x2c : 0x24),
            4, 0x61, 3};
        append(entry, put);
    }
    const unsigned char call[] = {0xd0, 0xd1, 0xd2, 0x44, 1, 2};
    if (rounds)
    {
        append(entry, call);
        const unsigned char timing[] = {0x29, 0x5d, 1, 0x2c, 5, 0x4f, 1, 1};
        append(entry, timing);
        for (size_t i = 1; i < rounds; ++i)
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
    body(abc, 0, 4, 4, 0, 1, &entry[0], entry.size());

    const unsigned char setup[] = {0x24, 0, 0xd7, 0x24, 0, 0x63, 4};
    Bytes code(setup, setup + sizeof(setup));
    if (which == WriteBeforeRead)
    {
        const unsigned char increment[] = {0xc2, 4};
        append(code, increment);
    }
    const unsigned char operands[] = {0x62, 4, 0xd1};
    append(code, operands);
    if (which == Literal)
    {
        const unsigned char literal[] = {0x2c, 4};
        append(code, literal);
    }
    else
    {
        const bool moving = (which >= Changing && which <= FirstString) || which == WriteBeforeRead;
        code.push_back(moving ? 0xd3 : 0xd2);
    }
    const unsigned char read[] = {
        0x66, 3, 0xa0, 0x63, 4, /* sum += map[key] */
        0xc2, 3, 0xd3
    };
    append(code, read);
    repeat(code, sizeof(setup), count);
    const unsigned char result[] = {0x62, 4, 0x48};
    append(code, result);
    body(abc, 1, 3, 5, 0, 0, &code[0], code.size());
    return movie(abc, 0, false, 10);
}


/* EN: One complete playback result. / RU: Итог одного запуска. */
struct Outcome
{
    FVM_Result status;              /* Playback status. */
    unsigned long work;             /* Logical instruction count. */
    unsigned long native;           /* All native entries. */
    unsigned long regions;          /* Forward fragments only. */
    double start;                   /* Post-warmup time in ms. */
    double end;                     /* Last trace time in ms. */
    std::vector<std::string> lines; /* Owned trace strings. */
};


/* EN: Save the single counted trace argument and its timestamp in data.
 * RU: Сохранить в data единственную строку trace с длиной и временем вызова. */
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


/* EN: Run swf under mode with the given work limit and collect guest-visible results.
 * RU: Запустить swf в режиме mode с бюджетом limit и собрать видимые скрипту результаты. */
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


/* EN: Compare traces and exact stops at every work limit for which.
 * RU: Сравнить вывод и точные остановки на всех границах бюджета для which. */
bool check(Case which, const char *expected, bool require)
{
    const Bytes swf = program(which, 3, 0);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, expected))
    {
        std::fprintf(stderr, "case %d interpreter %d got %s expected %s\n", which, base.status,
            base.lines.empty() ? "" : base.lines[0].c_str(), expected);
        return false;
    }
    for (unsigned long limit = 0; limit <= base.work; ++limit)
    {
        const Outcome ref = limit ? play(swf, Modes[0], limit) : base;
        for (size_t i = 1; i < sizeof(Modes) / sizeof(*Modes); ++i)
        {
            const Outcome out = play(swf, Modes[i], limit);
            const unsigned long loops = i == 2 && which <= LastString ? 1 : 0;
            if (out.status != ref.status || out.work != ref.work || out.lines != ref.lines ||
                (require && !limit && out.native - out.regions != 2 + loops))
            {
                std::fprintf(stderr, "case %d mode %d limit %lu status %d/%d work %lu/%lu native %lu regions %lu\n",
                    which, Modes[i], limit, out.status, ref.status, out.work, ref.work, out.native, out.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: Time warmed calls for which with identical counts and expected output.
 * RU: Замерить прогретые вызовы which с одинаковым объёмом работы и проверкой результата. */
bool benchmark(Case which, const char *expected)
{
    const Bytes swf = program(which, 1024, 8);
    const char *names[] = {"interpreter", "legacy", "register"};
    unsigned long work = 0;
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        std::vector<double> times;
        for (size_t sample = 0; sample < 7; ++sample)
        {
            const Outcome out = play(swf, Modes[i], 0);
            if (out.status != FVM_OK || out.lines.size() != 2 || out.lines[0] != "start" || out.lines[1] != expected ||
                (work && work != out.work) || !(out.end > out.start))
            {
                return false;
            }
            work = out.work;
            times.push_back(out.end - out.start);
        }
        std::sort(times.begin(), times.end());
        std::printf("Dictionary %s %s %.4f ms, 8 x 1024 reads, %lu work\n",
            which == Text ? "fixed string" : "changing Number", names[i], times[times.size() / 2], work);
    }
    return true;
}
}


/* EN: Run compulsory parity, optional native admission or timings as selected by argv.
 * RU: По argv запустить проверку результатов, входа в машинный цикл или замеры. */
int main(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--benchmark") == 0)
    {
        return benchmark(Text, "4096") && benchmark(Changing, "523776") ? 0 : 1;
    }
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-dictionary") == 0;
    if (!check(Text, "12", require) || !check(Identity, "12", require) || !check(Number, "12", require) ||
        !check(Literal, "12", require) || !check(Changing, "3", require) || !check(LastMiss, "NaN", require) ||
        !check(LastString, "1key", require) || !check(FirstString, "0key12", require) ||
        !check(WriteBeforeRead, "6", require) || !check(Missing, "NaN", require) ||
        !check(OtherValue, "0keykeykey", require) || !check(OtherReceiver, "12", require))
    {
        return 1;
    }
    std::puts("PASS Dictionary register guards, typed keys, results and exact work");
    return 0;
}

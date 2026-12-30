/* Copyright (c) 2026 bhgv
 * EN: Assemble, run and time public indexed access in real SWF methods.
 * RU: Собирать, запускать и измерять индексный доступ в настоящих методах SWF.
 */
#ifndef FVM_TEST_AVM2_REGISTER_INDEX_FIXTURE_HPP
#define FVM_TEST_AVM2_REGISTER_INDEX_FIXTURE_HPP
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/exception.h"
#include "../ports/monotonic_port.h"
#include "../src/core/runtime.hpp"
#include <algorithm>
#include <cstdio>

namespace
{
using namespace avm2_test;
const FVM_ExecutionMode Modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};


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


/* EN: One complete playback result. / RU: Итог одного запуска. */
struct Outcome
{
    double error;                   /* Observable error ID if the guest raised one. */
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


/* EN: Optionally configure the isolated context immediately before first playback.
 * RU: Необязательно настроить отдельный контекст перед первым запуском. */
typedef FVM_Result (*PlaybackSetup)(FVM_Context *, void *);


/* EN: Run swf under mode with the given work limit and collect guest-visible results.
 * RU: Запустить swf в режиме mode с бюджетом limit и собрать видимые скрипту результаты. */
Outcome play(const Bytes &swf, FVM_ExecutionMode mode, unsigned long limit,
    PlaybackSetup setup = 0, void *data = 0)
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
        fvm_swf_root(context, &root) == FVM_OK && fvm_avm1_set_trace_rooted(context, observe, &out, 0) == FVM_OK &&
        (!setup || setup(context, data) == FVM_OK))
    {
        out.status = fvm_movieclip_advance(context, root, 1);
        out.work = context->avm1_steps;
        out.native = context->execution_mode.stats.native_entries;
        out.regions = context->execution_mode.abc_register_regions;
        FVM_Value error, id;
        if (out.status == FVM_EXCEPTION && fvm_exception_get(context, &error) == FVM_OK &&
            error.type == FVM_VALUE_OBJECT && fvm_object_get(context, error.object, "errorID", &id) == FVM_OK &&
            id.type == FVM_VALUE_NUMBER)
        {
            out.error = id.number;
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
    return out;
}


/* EN: Time the warm workload described by label and workload, checking result and work.
 * RU: Измерить прогретый сценарий label с нагрузкой workload, сверяя результат и работу. */
bool measure(const Bytes &swf, const char *label, const char *expected, const char *workload = "8 x 1024 iterations")
{
    const char *names[] = {"interpreter", "legacy", "register"};
    unsigned long work = 0;
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        std::vector<double> times;
        unsigned long regions = 0;
        for (size_t sample = 0; sample < 7; ++sample)
        {
            const Outcome out = play(swf, Modes[i], 0);
            if (out.status != FVM_OK || out.lines.size() != 2 || out.lines[0] != "start" || out.lines[1] != expected ||
                (work && work != out.work) || (sample && regions != out.regions) || !(out.end > out.start))
            {
                return false;
            }
            work = out.work;
            regions = out.regions;
            times.push_back(out.end - out.start);
        }
        std::sort(times.begin(), times.end());
        std::printf("%s %s %.4f ms, %s, work=%lu regions=%lu\n",
            label, names[i], times[times.size() / 2], workload, work, regions);
    }
    return true;
}
}
#endif

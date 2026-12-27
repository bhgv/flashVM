/* Copyright (c) 2026 bhgv
 * EN: Real ASC SWF touch event fields and interleaved contact delivery.
 * RU: Поля событий касания ASC SWF и чередование контактов.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/input.h"
#include "flashvm/touch.h"
#include "flashvm/gc.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <limits>

namespace
{
using namespace avm2_test;


/* EN: Construct a known, counted sensor sample.
 * RU: Создать известный отсчёт датчика с указанным размером. */
FVM_TouchSample point(long id, int primary, double x, double y)
{
    FVM_TouchSample sample;
    sample.struct_size = sizeof(sample);
    sample.point_id = id;
    sample.primary = primary;
    sample.stage_x = x;
    sample.stage_y = y;
    sample.size_x = 4;
    sample.size_y = 6;
    sample.pressure = 0.5;
    return sample;
}


/* EN: Reject static names before running any guest code in older profiles.
 * RU: Отклонить статические имена до исполнения в старых профилях. */
bool deny(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &film, FVM_AVM2ApiProfile profile)
{
    FVM_Context *context = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_load_memory(context, &film[0], film.size()) == FVM_UNSUPPORTED &&
        fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.native_entries && !stats.interpreter_entries;
    fvm_context_destroy(context);
    return ok;
}


/* EN: Deliver two unrelated points through the existing scene path and GC.
 * RU: Доставить два независимых контакта через существующий путь сцены и GC. */
bool play(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &film,
          const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    FVM_TouchSample a = point(11, 1, 30, 40);
    FVM_TouchSample b = point(22, 0, 110, 60);
    Trace output;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP10_1) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_input_dispatch_touch(context, FVM_TOUCH_BEGIN, &a) == FVM_NOT_FOUND &&
        first_frame(film, output, context) == FVM_OK &&
        fvm_input_set_pointer(context, 1, 2) == FVM_OK;
    if (ok)
    {
        const size_t count = output.lines.size();
        FVM_TouchSample invalid = a;
        invalid.pressure = -1;
        ok = fvm_input_dispatch_touch(context, FVM_TOUCH_BEGIN, &invalid) == FVM_INVALID_ARGUMENT;
        invalid = a;
        invalid.primary = 2;
        ok = ok && fvm_input_dispatch_touch(context, FVM_TOUCH_BEGIN, &invalid) == FVM_INVALID_ARGUMENT;
        invalid = a;
        invalid.stage_x = std::numeric_limits<double>::infinity();
        ok = ok && fvm_input_dispatch_touch(context, FVM_TOUCH_BEGIN, &invalid) == FVM_INVALID_ARGUMENT;
        invalid = a;
        invalid.struct_size = 0;
        ok = ok && fvm_input_dispatch_touch(context, FVM_TOUCH_BEGIN, &invalid) == FVM_INVALID_ARGUMENT &&
            output.lines.size() == count &&
            fvm_input_dispatch_touch(context, FVM_TOUCH_BEGIN, &a) == FVM_OK &&
            fvm_input_dispatch_touch(context, FVM_TOUCH_BEGIN, &b) == FVM_OK &&
            fvm_gc_collect(context, 0) == FVM_OK;
        a.stage_x = 32; a.stage_y = 44;
        b.stage_x = 112; b.stage_y = 64;
        ok = ok && fvm_input_dispatch_touch(context, FVM_TOUCH_MOVE, &a) == FVM_OK;
        FVM_TouchSample unknown = a;
        unknown.size_x = unknown.size_y = unknown.pressure = std::numeric_limits<double>::quiet_NaN();
        ok = ok && fvm_input_dispatch_touch(context, FVM_TOUCH_MOVE, &unknown) == FVM_OK &&
            fvm_input_dispatch_touch(context, FVM_TOUCH_END, &b) == FVM_OK &&
            fvm_gc_collect(context, 0) == FVM_OK &&
            fvm_input_dispatch_touch(context, FVM_TOUCH_END, &a) == FVM_OK &&
            fvm_input_dispatch_touch(context, FVM_TOUCH_TAP, &a) == FVM_OK;
        double x = 0, y = 0;
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        ok = ok && fvm_input_get_pointer(context, &x, &y) == FVM_OK && x == 1 && y == 2 &&
            output.lines == expected && fvm_execution_get_stats(context, &stats) == FVM_OK;
        ok = ok && (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
        if (ok)
        {
            std::printf("PASS contact delivery mode %d native=%lu fallback=%lu\n", mode,
                static_cast<unsigned long>(stats.native_entries), static_cast<unsigned long>(stats.fallbacks));
        }
    }
    if (!ok)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: ASC runner supplies its source-built SWF and trace.
 * RU: ASC-раннер передаёт собранный из исходника SWF и трассу. */
int main(int argc, char **argv)
{
    if (argc != 5 || std::strcmp(argv[4], "1"))
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    const bool old = !std::strcmp(argv[1], "--unsupported-reference");
    if (!old && std::strcmp(argv[1], "--reference"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes film(start, std::istreambuf_iterator<char>());
    std::ifstream trace(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(trace, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || film[3] != (old ? 9 : 10) || expected.empty() ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile excluded[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9, FVM_AVM2_API_FP10_0};
    bool ok = true;
    for (size_t i = 0; i < sizeof(excluded) / sizeof(excluded[0]); ++i)
    {
        ok = deny(runtime, FVM_EXECUTION_INTERPRETER, film, excluded[i]) &&
            deny(runtime, FVM_EXECUTION_JIT, film, excluded[i]) && ok;
    }
    if (old)
    {
        ok = deny(runtime, FVM_EXECUTION_INTERPRETER, film, FVM_AVM2_API_FP10_1) &&
            deny(runtime, FVM_EXECUTION_JIT, film, FVM_AVM2_API_FP10_1) && ok;
    }
    else
    {
        ok = play(runtime, FVM_EXECUTION_INTERPRETER, film, expected) &&
            play(runtime, FVM_EXECUTION_JIT, film, expected) && ok;
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

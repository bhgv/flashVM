/* Copyright (c) 2026 bhgv
 * EN: Real ASC movie, two independently configured contexts and shared C mode.
 * RU: Реальный ролик ASC, два независимых контекста и общий режим C.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/touch.h"
#include "flashvm/gc.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>


namespace
{
using namespace avm2_test;


/* EN: Static class names must fail before any code enters older profiles.
 * RU: Статические имена должны отклоняться до исполнения в старых профилях. */
bool deny(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film,
          FVM_AVM2ApiProfile profile)
{
    FVM_Context *context = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, engine, 0) == FVM_OK &&
        fvm_load_memory(context, &film[0], film.size()) == FVM_UNSUPPORTED &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        !stats.interpreter_entries && !stats.native_entries;
    fvm_context_destroy(context);
    return ok;
}


/* EN: Verify host declaration, script writes and context independence.
 * RU: Проверить декларацию хоста, запись скрипта и независимость контекстов. */
bool play(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film,
          const std::vector<std::string> &expected)
{
    FVM_Context *a = 0, *b = 0;
    unsigned long count = 99;
    FVM_MultitouchMode mode = FVM_MULTITOUCH_MODE_NONE;
    Trace first, second;
    FVM_ExecutionStats stats_a, stats_b;
    stats_a.struct_size = sizeof(stats_a);
    stats_b.struct_size = sizeof(stats_b);
    bool ok = fvm_context_create(runtime, &a) == FVM_OK &&
        fvm_context_create(runtime, &b) == FVM_OK &&
        fvm_context_set_avm2_api_profile(a, FVM_AVM2_API_FP10_1) == FVM_OK &&
        fvm_context_set_avm2_api_profile(b, FVM_AVM2_API_FP10_1) == FVM_OK &&
        fvm_execution_set_mode(a, engine, 0) == FVM_OK &&
        fvm_execution_set_mode(b, engine, 0) == FVM_OK &&
        fvm_input_get_max_touch_points(a, &count) == FVM_OK && count == 0 &&
        fvm_input_get_multitouch_mode(a, &mode) == FVM_OK && mode == FVM_MULTITOUCH_MODE_GESTURE &&
        fvm_input_set_max_touch_points(b, 5) == FVM_OK &&
        fvm_input_set_multitouch_mode(b, FVM_MULTITOUCH_MODE_TOUCH_POINT) == FVM_OK &&
        fvm_input_set_max_touch_points(b, 2147483648UL) == FVM_INVALID_ARGUMENT &&
        fvm_input_set_multitouch_mode(b, static_cast<FVM_MultitouchMode>(3)) == FVM_INVALID_ARGUMENT &&
        fvm_input_get_max_touch_points(b, 0) == FVM_INVALID_ARGUMENT &&
        fvm_input_get_multitouch_mode(b, 0) == FVM_INVALID_ARGUMENT &&
        fvm_input_get_max_touch_points(b, &count) == FVM_OK && count == 5 &&
        fvm_input_get_multitouch_mode(b, &mode) == FVM_OK && mode == FVM_MULTITOUCH_MODE_TOUCH_POINT;
    if (ok)
    {
        ok = first_frame(film, first, a) == FVM_OK && first.lines == expected &&
            fvm_input_get_multitouch_mode(a, &mode) == FVM_OK && mode == FVM_MULTITOUCH_MODE_NONE &&
            fvm_input_get_multitouch_mode(b, &mode) == FVM_OK && mode == FVM_MULTITOUCH_MODE_TOUCH_POINT &&
            fvm_gc_collect(a, 0) == FVM_OK;
        std::vector<std::string> configured = expected;
        if (configured.size() != 9)
        {
            ok = false;
        }
        else
        {
            configured[2] = "initial touchPoint";
            configured[3] = "host 5 true false true";
            configured[7] = "readonly true 5";
            ok = ok && first_frame(film, second, b) == FVM_OK && second.lines == configured;
        }
        ok = ok && fvm_input_get_multitouch_mode(b, &mode) == FVM_OK && mode == FVM_MULTITOUCH_MODE_NONE &&
            fvm_input_get_max_touch_points(a, &count) == FVM_OK && count == 0 &&
            fvm_input_get_max_touch_points(b, &count) == FVM_OK && count == 5 &&
            fvm_gc_collect(b, 0) == FVM_OK &&
            fvm_execution_get_stats(a, &stats_a) == FVM_OK &&
            fvm_execution_get_stats(b, &stats_b) == FVM_OK;
        ok = ok && (engine == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats_a.native_entries && stats_b.native_entries && !stats_a.fallbacks && !stats_b.fallbacks :
            stats_a.interpreter_entries && stats_b.interpreter_entries &&
            !stats_a.native_entries && !stats_b.native_entries);
    }
    if (ok)
    {
        std::printf("PASS Multitouch context mode %d native=%lu/%lu fallback=%lu/%lu\n",
            engine, static_cast<unsigned long>(stats_a.native_entries),
            static_cast<unsigned long>(stats_b.native_entries),
            static_cast<unsigned long>(stats_a.fallbacks), static_cast<unsigned long>(stats_b.fallbacks));
    }
    else
    {
        for (size_t i = 0; i < first.lines.size(); ++i)
        {
            std::fprintf(stderr, "default: %s\n", first.lines[i].c_str());
        }
        for (size_t i = 0; i < second.lines.size(); ++i)
        {
            std::fprintf(stderr, "configured: %s\n", second.lines[i].c_str());
        }
    }
    fvm_context_destroy(b);
    fvm_context_destroy(a);
    return ok;
}
}


/* EN: The source runner provides one validated movie and its expected trace.
 * RU: Раннер исходников передаёт фильм и ожидаемую трассу. */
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
    if (film.size() < 8 || film[3] != (old ? 9 : 10) || expected.size() != 9 ||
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

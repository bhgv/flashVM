/* Copyright (c) 2026 bhgv
 * EN: Real ASC movie, exact String vectors and AMF3 aliases.
 * RU: Реальный ролик ASC, точные векторы String и псевдонимы AMF3.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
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


/* EN: Run the real movie, check exact types, bytes and aliases.
 * RU: Запустить реальный фильм, проверить точные типы, байты и псевдонимы. */
bool play(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film,
          const std::vector<std::string> &expected, FVM_AVM2ApiProfile profile)
{
    FVM_Context *context = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    Trace trace;
    const bool ready = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, engine, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const bool ok = ready && first_frame(film, trace, context) == FVM_OK &&
        trace.lines == expected && fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (engine == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    if (ok)
    {
        std::printf("PASS String vectors profile %d mode %d native=%lu fallback=%lu\n",
            profile, engine, static_cast<unsigned long>(stats.native_entries),
            static_cast<unsigned long>(stats.fallbacks));
    }
    else
    {
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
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
    if (film.size() < 8 || film[3] != (old ? 9 : 10) || expected.size() != 12 ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile excluded[] = {FVM_AVM2_API_FP9};
    bool ok = true;
    for (size_t i = 0; i < sizeof(excluded) / sizeof(excluded[0]); ++i)
    {
        ok = deny(runtime, FVM_EXECUTION_INTERPRETER, film, excluded[i]) &&
            deny(runtime, FVM_EXECUTION_JIT, film, excluded[i]) && ok;
    }
    if (old)
    {
        const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1};
        for (size_t i = 0; i < sizeof(profiles) / sizeof(*profiles); ++i)
        {
            ok = deny(runtime, FVM_EXECUTION_INTERPRETER, film, profiles[i]) &&
                deny(runtime, FVM_EXECUTION_JIT, film, profiles[i]) && ok;
        }
    }
    else
    {
        const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1};
        for (size_t i = 0; i < sizeof(profiles) / sizeof(*profiles); ++i)
        {
            ok = play(runtime, FVM_EXECUTION_INTERPRETER, film, expected, profiles[i]) &&
                play(runtime, FVM_EXECUTION_JIT, film, expected, profiles[i]) && ok;
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

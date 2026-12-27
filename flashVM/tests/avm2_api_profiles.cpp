/* Copyright (c) 2026 bhgv
 * EN: Run source-compiled AVM2 movies with independent native-name profiles.
 * RU: Запускать AVM2-ролики из исходников с независимыми профилями имён.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/touch.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Static name refusal occurs before execution; string-only lookup runs.
 * RU: Статическое имя отклоняется до исполнения; поиск по строке исполняется. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &film,
         FVM_AVM2ApiProfile profile, bool static_name, const std::vector<std::string> &trace)
{
    FVM_Context *context = 0;
    FVM_AVM2ApiProfile selected = FVM_AVM2_API_AUTO;
    const bool visible = film[3] >= 10 && profile != FVM_AVM2_API_FP9;
    const bool ready = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK &&
        selected == FVM_AVM2_API_AUTO &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, static_cast<FVM_AVM2ApiProfile>(1)) == FVM_INVALID_ARGUMENT &&
        fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == profile &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    Trace output;
    const FVM_Result result = ready ? first_frame(film, output, context) : FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    bool ok = ready && fvm_execution_get_stats(context, &stats) == FVM_OK;
    if (static_name && !visible)
    {
        ok = ok && result == FVM_UNSUPPORTED && output.lines.empty() &&
            !stats.native_entries && !stats.interpreter_entries &&
            fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == profile &&
            fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP10_1) == FVM_OK;
    }
    else
    {
        std::vector<std::string> expected = trace;
        if (!static_name && !visible)
        {
            expected.clear();
            expected.push_back("sample false");
            expected.push_back("vector3d false");
            expected.push_back("lookup false");
            expected.push_back("old true");
            expected.push_back("touch false");
            expected.push_back("multitouch false false");
            expected.push_back("gestures false false false false");
        }
        const bool touch_visible = film[3] >= 10 &&
            (profile >= FVM_AVM2_API_FP10_1 || (film[3] >= 11 && profile == FVM_AVM2_API_AUTO));
        if (!static_name && touch_visible)
        {
            expected[expected.size() - 3] = "touch true";
            expected[expected.size() - 2] = "multitouch true true";
            expected.back() = "gestures true true true true";
        }
        ok = ok && result == FVM_OK && output.lines == expected &&
            fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_AUTO) == FVM_INVALID_ARGUMENT &&
            fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == profile &&
            fvm_gc_collect(context, 0) == FVM_OK;
        if (ok && !static_name)
        {
            FVM_TouchSample sample = {sizeof(FVM_TouchSample), 1, 1, 0, 0, 1, 1, 1};
            const size_t count = output.lines.size();
            ok = fvm_input_dispatch_touch(context, FVM_TOUCH_EVENT_BEGIN, &sample) ==
                (touch_visible ? FVM_OK : FVM_UNSUPPORTED) && output.lines.size() == count;
        }
        // EN: Invalid replacement must retain the loaded root and its catalogue.
        // RU: Ошибочная замена не должна менять корень и его каталог.
        if (ok)
        {
            Bytes future = film;
            future[3] = 14;
            FVM_Object *current = 0;
            ok = fvm_load_memory(context, &future[0], future.size()) == FVM_UNSUPPORTED &&
                fvm_swf_root(context, &current) == FVM_OK && current == output.root;
            if (ok && film[0] == 'C')
            {
                Bytes truncated = film;
                truncated.pop_back();
                ok = fvm_load_memory(context, &truncated[0], truncated.size()) == FVM_INVALID_ARGUMENT &&
                    fvm_swf_root(context, &current) == FVM_OK && current == output.root;
            }
        }
        ok = ok && (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
    }
    std::printf("%cWS %u profile %d mode %d static=%d: %s (%d; native=%lu)\n",
        film[0], static_cast<unsigned int>(film[3]), profile, mode, static_name,
        ok ? "PASS" : "FAIL", result, static_cast<unsigned long>(ok ? stats.native_entries : 0));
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


/* EN: Every generated image is checked in seven profiles and two real engines.
 * RU: Каждый собранный образ проверяется в семи профилях и двух движках. */
int main(int argc, char **argv)
{
    if (argc != 4 || (std::strcmp(argv[1], "--static") && std::strcmp(argv[1], "--reflect")))
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes film(start, std::istreambuf_iterator<char>());
    std::ifstream expected(argv[3]);
    std::vector<std::string> trace;
    std::string line;
    while (std::getline(expected, line))
    {
        trace.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || trace.empty() || (film[3] < 9 || film[3] > 13) ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1, FVM_AVM2_API_FP10_2, FVM_AVM2_API_FP10_3, FVM_AVM2_API_FP11_0};
    const bool static_name = !std::strcmp(argv[1], "--static");
    bool ok = true;
    for (size_t i = 0; i < sizeof(profiles) / sizeof(profiles[0]); ++i)
    {
        ok = run(runtime, FVM_EXECUTION_INTERPRETER, film, profiles[i], static_name, trace) && ok;
        ok = run(runtime, FVM_EXECUTION_JIT, film, profiles[i], static_name, trace) && ok;
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

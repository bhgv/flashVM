/* Copyright (c) 2026 bhgv
 * EN: Real ASC-generated SWF and the same owner API in interpreter/JIT.
 * RU: Настоящий SWF из ASC и единый API владельца в интерпретаторе/JIT.
 */
#include "avm2_fixture.hpp"
#include "../src/core/runtime.hpp"
#include "flashvm/avm1_microphone.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Only an explicitly initialized test adapter confirms the request.
 * RU: Запрос подтверждает только явно инициализированный тестовый адаптер. */
bool confirm(FVM_Context *context)
{
    FVM_MicrophoneEnhancedOptions options;
    unsigned long ticket = 0;
    fvm_avm1_microphone_enhanced_init(&options);
    if (fvm_avm1_microphone_enhanced_take(context, &ticket, &options) != FVM_OK ||
        options.mode != FVM_MIC_ENHANCED_HEADSET || options.echo_path_ms != 256 ||
        options.non_linear_processing != 0 || !ticket)
    {
        return false;
    }
    options.is_voice_detected = 1;
    return fvm_avm1_microphone_enhanced_complete(context, ticket, &options) == FVM_OK &&
        fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK;
}


/* [GC:] EN: Run one historical profile, execution mode and adapter capability.
 * RU: Выполнить один исторический профиль, режим исполнения и вариант адаптера. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film,
    FVM_AVM2ApiProfile profile, unsigned int host)
{
    FVM_Context *context = 0;
    Trace output;
    output.image = &film;
    output.root = 0;
    const bool present = film[3] >= 12 &&
        (profile == FVM_AVM2_API_AUTO || profile >= FVM_AVM2_API_FP10_3);
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, engine, 0) == FVM_OK;
    FVM_Result result = ok ? fvm_load_memory(context, &film[0], film.size()) : FVM_ERROR;
    if (result == FVM_OK)
    {
        result = fvm_standard_install(context);
    }
    if (result == FVM_OK)
    {
        result = fvm_swf_root(context, &output.root);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_trace_rooted(context, trace, &output, 0);
    }
    if (result == FVM_OK && host)
    {
        result = fvm_avm1_set_microphone_source(context, "Test source");
    }
    if (result == FVM_OK && host == 2)
    {
        FVM_MicrophoneEnhancedOptions applied;
        fvm_avm1_microphone_enhanced_init(&applied);
        result = fvm_avm1_microphone_enhanced_adapter(context, FVM_MIC_ENHANCED_MODE_ALL, &applied);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_advance(context, output.root, 1);
    }
    if (present)
    {
        std::vector<std::string> expected;
        expected.push_back("defaults fullDuplex 128 true -1 true false");
        expected.push_back(host == 2 ? "devices true true true" : host == 1 ?
            "devices true false true" : "devices false false true");
        if (host)
        {
            expected.push_back(host == 2 ? "options true true true" : "options false true true");
        }
        if (host == 2)
        {
            expected.push_back("same true true");
            expected.push_back("before fullDuplex 128");
            expected.push_back("after headset 256 false 1");
        }
        ok = ok && result == FVM_OK && (host != 2 || confirm(context)) && output.lines == expected;
    }
    else
    {
        ok = ok && result == FVM_UNSUPPORTED && output.lines.empty();
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    ok = ok && fvm_execution_get_stats(context, &stats) == FVM_OK;
    if (ok)
    {
        ok = present ? (engine == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries) :
            !stats.native_entries && !stats.interpreter_entries;
    }
    std::printf("Enhanced microphone SWF %u profile %d mode %d host %u: %s native=%lu\n",
        unsigned(film[3]), int(profile), int(engine), host, ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0));
    if (!ok)
    {
        std::fprintf(stderr, "result %d\n", result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Four containers, all six profile selectors and three host states.
 * RU: Четыре контейнера, все шесть профилей и три состояния хоста. */
int main(int argc, char **argv)
{
    if (argc != 2)
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    std::ifstream input(argv[1], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes film(start, std::istreambuf_iterator<char>());
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || film[3] < 9 || film[3] > 12 ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1, FVM_AVM2_API_FP10_2, FVM_AVM2_API_FP10_3};
    bool ok = true;
    for (size_t i = 0; i < sizeof(profiles) / sizeof(*profiles); ++i)
    {
        for (unsigned int host = 0; host <= 2; ++host)
        {
            ok = run(runtime, FVM_EXECUTION_INTERPRETER, film, profiles[i], host) && ok;
            ok = run(runtime, FVM_EXECUTION_JIT, film, profiles[i], host) && ok;
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

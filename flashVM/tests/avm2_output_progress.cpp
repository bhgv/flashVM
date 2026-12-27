// Copyright (c) 2026 bhgv
// EN: Verify native event values, historical profiles and loopback output with both engines.
// RU: Проверить данные события, исторические профили и TCP-вывод в обоих движках.
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/avm2_socket.h"
#include "flashvm/avm1_connections.h"
#include "flashvm/execution_mode.h"
#include "flashvm/exception.h"
#include "flashvm/gc.h"
#include "thread_port.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

Bytes read_file(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    return Bytes(start, std::istreambuf_iterator<char>());
}

int permit(void *, const char *, const char *host, unsigned int)
{
    return std::strcmp(host, "127.0.0.1") == 0;
}


/* EN: Run a single real film or reject its static names before execution.
 * RU: Выполнить один реальный фильм либо отвергнуть имена до запуска. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, FVM_AVM2ApiProfile profile,
    const Bytes &film, bool network, bool allowed)
{
    FVM_Context *context = 0;
    if (film.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace trace_output;
    size_t unchanged = 99;
    FVM_Result status = fvm_avm2_socket_pending(context, 0, &unchanged) == FVM_INVALID_ARGUMENT && unchanged == 99 ?
        fvm_context_set_avm2_api_profile(context, profile) : FVM_ERROR;
    if (status == FVM_OK)
    {
        status = fvm_execution_set_mode(context, mode, 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_avm1_set_xml_socket_policy(context, permit, 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED);
    }
    if (status == FVM_OK)
    {
        status = first_frame(film, trace_output, context);
    }
    bool passed = false;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    if (network && !allowed)
    {
        passed = status == FVM_UNSUPPORTED && trace_output.lines.empty();
    }
    else
    {
        const char *const expected[] = {
            "default 0 0 true", "clone true 2.5 4294967296.5 true",
            "string [OutputProgressEvent type=\"outputProgress\" bubbles=false cancelable=false eventPhase=2 bytesPending=2.5 bytesTotal=4294967296.5]",
            "idle 0", "staged 1 3", "sent 1 true 0", "closed 0",
            "staged 2 3", "sent 2 true 0", "closed 0"
        };
        if (network && status == FVM_OK)
        {
            status = fvm_gc_collect(context, 0);
            int pending = 1;
            for (unsigned int step = 0; status == FVM_OK && pending &&
                trace_output.lines.size() < sizeof(expected) / sizeof(*expected) && step < 3000; ++step)
            {
                status = fvm_avm1_poll_connections(context, &pending);
                if (pending)
                {
                    fvm_port_thread_sleep_us(1000);
                }
            }
        }
        bool values = status == FVM_OK && network &&
            trace_output.lines == std::vector<std::string>(expected, expected + sizeof(expected) / sizeof(*expected));
        if (!network)
        {
            FVM_Value error;
            FVM_Value id;
            values = status == FVM_EXCEPTION && trace_output.lines.size() == 1 &&
                trace_output.lines[0] == (allowed ? "profile true true true false" : "profile false false false false") &&
                fvm_exception_get(context, &error) == FVM_OK && error.type == FVM_VALUE_OBJECT &&
                fvm_object_get(context, error.object, "errorID", &id) == FVM_OK &&
                id.type == FVM_VALUE_NUMBER && id.number == (allowed ? 1074 : 1056) &&
                fvm_exception_clear(context) == FVM_OK;
            if (!values && status == FVM_EXCEPTION && fvm_exception_get(context, &error) == FVM_OK &&
                error.type == FVM_VALUE_OBJECT && fvm_object_get(context, error.object, "errorID", &id) == FVM_OK &&
                id.type == FVM_VALUE_NUMBER)
            {
                std::fprintf(stderr, "Unexpected errorID %.0f\n", id.number);
            }
        }
        passed = values && fvm_gc_collect(context, 0) == FVM_OK &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
                stats.interpreter_entries && !stats.native_entries);
    }
    std::printf("Output progress SWF %u profile %d engine %d network %d: %s native=%lu\n",
        film[3], profile, mode, network, passed ? "PASS" : "FAIL",
        passed && !(network && !allowed) ? static_cast<unsigned long>(stats.native_entries) : 0UL);
    if (!passed)
    {
        std::fprintf(stderr, "status=%d\n", status);
        for (size_t i = 0; i < trace_output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace_output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}

int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--modes"))
    {
        std::printf("%d\n", fvm_jit_available() ? 2 : 1);
        return 0;
    }
    if (argc != 5)
    {
        return EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP10_3, FVM_AVM2_API_FP11_0};
    bool passed = true;
    for (size_t engine = 0; engine < (fvm_jit_available() ? 2U : 1U); ++engine)
    {
        for (size_t i = 0; i < sizeof(profiles) / sizeof(*profiles); ++i)
        {
            const bool newer = profiles[i] != FVM_AVM2_API_FP10_3;
            passed = verify(runtime, modes[engine], profiles[i], read_file(argv[1]), false, false) && passed;
            passed = verify(runtime, modes[engine], profiles[i], read_file(argv[2]), false, newer) && passed;
            passed = verify(runtime, modes[engine], profiles[i], read_file(argv[3]), true, false) && passed;
            passed = verify(runtime, modes[engine], profiles[i], read_file(argv[4]), true, newer) && passed;
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

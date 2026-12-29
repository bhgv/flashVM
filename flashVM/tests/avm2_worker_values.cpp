/* Copyright (c) 2026 bhgv
 * EN: Exercise AVM2 object results and explicit cell leases in both execution modes.
 * RU: Проверить результаты-объекты и явные ссылки на ячейки в обоих режимах AVM2.
 */
#include "avm2_worker_fixture.hpp"
#include "../ports/thread_port.h"
#include "../src/core/runtime.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/timers.h"
#ifdef FVM_TEST_ASYNC_STYX
#include "flashvm/styxrpc_channel.h"
#endif
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;
using namespace avm2_test::worker_values;

struct Probe
{
    FVM_Context *owner;         /* Owner of the SWF and its task handles. */
    bool native;                /* Worker must enter native code when the backend is present. */
    unsigned int version;       /* Original SWF version, preserved on the receiving heap. */
    FVM_AVM2ApiProfile profile;  /* EN: Requested selection. RU: Запрошенный профиль. */
    FVM_AsyncWorkerSetup host;  /* Original host services, inherited by the worker. */
    std::vector<std::string> lines; /* Collected only in the owner thread. */
};


/* EN: Confirm that the trace comes from a worker which actually entered the requested backend.
 * RU: Подтвердить, что trace вызван потоком, который действительно вошёл в нужный режим. */
FVM_Result observe_worker(FVM_Context *context, FVM_Object *, unsigned count, const FVM_Value *args, FVM_Value *, void *data)
{
    const Probe &probe = *static_cast<const Probe *>(data);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    if (context == probe.owner || count != 1 || args[0].type != FVM_VALUE_STRING ||
        std::strcmp(args[0].string, "worker") || fvm_execution_get_stats(context, &stats) != FVM_OK)
    {
        return FVM_ERROR;
    }
    const FVM_AVM2Movie *plan = fvm_avm2_domain_plan(context->avm2_calling_movie);
    const bool active = probe.native ? stats.native_entries == 1 && !stats.interpreter_entries && !stats.fallbacks :
        stats.interpreter_entries == 1 && !stats.native_entries;
    FVM_AVM2ApiProfile selected = FVM_AVM2_API_AUTO;
    return active && plan && plan->swf_version == probe.version && plan->api_profile == probe.profile &&
        fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == probe.profile ? FVM_OK : FVM_ERROR;
}


/* EN: Retain the host's session setup and add a worker trace probe.
 * RU: Сохранить настройку сессии хоста и добавить проверку trace потока. */
FVM_Result install(FVM_Context *worker, void *data)
{
    const FVM_AsyncWorkerSetup &host = static_cast<Probe *>(data)->host;
    const FVM_Result ready = host.install ? host.install(worker, host.state) : FVM_OK;
    return ready == FVM_OK ? fvm_avm1_set_trace_rooted(worker, observe_worker, data, 0) : ready;
}


/* EN: Record a trace on the owner thread. RU: Записать trace в потоке владельца. */
FVM_Result observe_owner(FVM_Context *context, FVM_Object *, unsigned count, const FVM_Value *args, FVM_Value *, void *data)
{
    Probe &probe = *static_cast<Probe *>(data);
    if (context != probe.owner || count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    probe.lines.push_back(std::string(args[0].string, fvm_value_string_size(args)));
    return FVM_OK;
}


/* EN: Deliver both callbacks with owner collection between them. The second
 * callback gets the result solely through the original Task's poll method.
 * RU: Доставить оба обработчика со сборкой у владельца между ними. Второй
 * обработчик получает результат только через poll исходной задачи. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, Variant variant, bool session = false,
         unsigned char version = 9, FVM_AVM2ApiProfile profile = FVM_AVM2_API_AUTO)
{
    const Bytes image = movie(script(variant), 0, false, version);
    Probe probe;
    probe.owner = 0;
    probe.version = version;
    probe.profile = profile;
    probe.native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    FVM_Object *root = 0;
    const bool ready = fvm_context_create(runtime, &probe.owner) == FVM_OK &&
        fvm_context_set_avm2_api_profile(probe.owner, profile) == FVM_OK &&
        fvm_execution_set_mode(probe.owner, mode, 0) == FVM_OK &&
        fvm_load_memory(probe.owner, &image[0], image.size()) == FVM_OK &&
        fvm_standard_install(probe.owner) == FVM_OK && fvm_swf_root(probe.owner, &root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(probe.owner, observe_owner, &probe, 0) == FVM_OK;
    FVM_Result result = ready ? FVM_OK : FVM_ERROR;
#ifdef FVM_TEST_ASYNC_STYX
    if (result == FVM_OK && session)
    {
        result = fvm_styxrpc_local_channels(probe.owner);
    }
#endif
    if (result == FVM_OK)
    {
        probe.host = probe.owner->async_setup;
        FVM_AsyncWorkerSetup setup = probe.host;
        setup.install = install;
        setup.state = &probe;
        fvm_async_worker_setup(probe.owner, &setup);
        result = fvm_movieclip_advance(probe.owner, root, 1);
    }
    bool collected = false;
    for (unsigned int attempt = 0; result == FVM_OK && probe.lines.size() < 2 && attempt < 5000; ++attempt)
    {
        if (probe.lines.size() == 1 && !collected)
        {
            unsigned long reclaimed;
            result = fvm_gc_collect(probe.owner, &reclaimed);
            collected = result == FVM_OK;
        }
        if (result == FVM_OK)
        {
            unsigned delivered;
            result = fvm_timers_poll(probe.owner, &delivered);
        }
        fvm_port_thread_sleep_us(1000);
    }
    const char *expected = variant == Graph ? "true 0 30 true true 4 payload 65280 4 0 littleEndian true true 0 65280 a true true 3 -1 true true true -1 true true 2 10 6 7" :
        (variant == Created ? "true 0 77 4" : (variant == Queued ? "true 0 42 42 false" : (variant == Dynamic ? "true 0 42 42 95" : "true 0 42 42")));
    const char *again = variant == Graph ? "50 4" : (variant == Created ? "48 4" : "48 48");
    const bool passed = result == FVM_OK && collected && probe.lines.size() == 2 &&
        probe.lines[0] == expected && probe.lines[1] == again;
    if (!passed)
    {
        std::fprintf(stderr, "AS3 worker value variant %d mode %d returned %d and %lu trace lines\n",
            variant, mode, result, static_cast<unsigned long>(probe.lines.size()));
        for (size_t i = 0; i < probe.lines.size(); ++i)
        {
            std::fprintf(stderr, "trace: %s\n", probe.lines[i].c_str());
        }
        FVM_ExceptionInfo problem;
        if (probe.owner && fvm_exception_info(probe.owner, &problem) == FVM_OK)
        {
            std::fprintf(stderr, "%s %s\n", problem.operation, problem.message);
        }
    }
    else
    {
        std::printf("SWF %u AS3 worker value variant %d (%s) passed in %s\n", static_cast<unsigned int>(version), variant,
            session ? "StyxRPC" : "local transport", probe.native ? "native AVM2 code" : "the AVM2 interpreter");
    }
    fvm_context_destroy(probe.owner);
    return passed;
}


/* EN: Parse a canonical Player version. Return zero for unsupported input.
 * RU: Прочитать каноническую версию Player. Вернуть ноль при ошибке. */
unsigned char player_version(const char *version)
{
    unsigned int target = 0;
    for (const char *digit = version; *digit; ++digit)
    {
        if (*digit < '0' || *digit > '9' || (!target && *digit == '0'))
        {
            return 0;
        }
        target = target * 10U + static_cast<unsigned int>(*digit - '0');
        if (target > 43)
        {
            return 0;
        }
    }
    if (target < 9)
    {
        return 0;
    }
    return static_cast<unsigned char>(target);
}


/* EN: Write one paired movie to path after validating version. Return process status.
 * RU: Записать парный фильм по пути path после проверки версии. Вернуть код завершения. */
int emit_pair(const char *path, unsigned char version)
{
    if (!version)
    {
        return EXIT_FAILURE;
    }
    const Bytes image = movie(script(Paired), 0, false, version);
    FILE *file = std::fopen(path, "wb");
    if (!file)
    {
        return EXIT_FAILURE;
    }
    const bool written = std::fwrite(&image[0], 1, image.size(), file) == image.size();
    const int closed = std::fclose(file);
    return written && !closed ? EXIT_SUCCESS : EXIT_FAILURE;
}
}


/* EN: Validate both dispatch paths. RU: Проверить оба пути исполнения. */
int main(int argc, char **argv)
{
    if ((argc == 3 || argc == 4) && !std::strcmp(argv[1], "--paired-swf"))
    {
        return emit_pair(argv[2], argc == 4 ? player_version(argv[3]) : 9);
    }
    const unsigned char selected = argc == 3 && !std::strcmp(argv[1], "--worker-swf") ?
        player_version(argv[2]) : 0;
    if (argc != 1 && !selected)
    {
        return EXIT_FAILURE;
    }
    FVM_Runtime *runtime = 0;
    FVM_Config config;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = true;
    const unsigned char last = selected ? selected : 10;
    for (unsigned char version = selected ? selected : 9; passed && version <= last; ++version)
    {
        for (Variant variant = Graph; passed && variant < Paired; variant = static_cast<Variant>(variant + 1))
        {
            passed = run(runtime, FVM_EXECUTION_INTERPRETER, variant, false, version) &&
                run(runtime, FVM_EXECUTION_JIT, variant, false, version);
#ifdef FVM_TEST_ASYNC_STYX
            if (passed && variant != Queued)
            {
                passed = run(runtime, FVM_EXECUTION_INTERPRETER, variant, true, version) &&
                    run(runtime, FVM_EXECUTION_JIT, variant, true, version);
            }
#endif
        }
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_FP9, FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1};
    for (size_t i = 0; !selected && passed && i < sizeof(profiles) / sizeof(profiles[0]); ++i)
    {
        passed = run(runtime, FVM_EXECUTION_INTERPRETER, Graph, false, 10, profiles[i]) &&
            run(runtime, FVM_EXECUTION_JIT, Graph, false, 10, profiles[i]);
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

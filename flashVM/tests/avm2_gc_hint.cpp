/* Copyright (c) 2026 bhgv
 * EN: Check the GC scheduling hint across SWF12/13 and seven API profiles.
 * RU: Проверить подсказку GC для SWF12/13 и семи профилей API.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "../src/core/native_call_guard.hpp"
#include <limits>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Read owned bytes from path; empty if unreadable.
 * RU: Прочитать собственные байты path; пусто, если файл недоступен. */
Bytes read_file(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    return Bytes(start, std::istreambuf_iterator<char>());
}


/* EN: Allocate count unrooted objects on the owner, with no guest safe points.
 * RU: Выделить count неукоренённых объектов у владельца без гостевых safe point. */
bool allocate(FVM_Context *context, unsigned int count)
{
    while (count--)
    {
        FVM_Object *object = 0;
        if (fvm_object_create(context, &object) != FVM_OK)
        {
            return false;
        }
    }
    return true;
}


/* EN: Check deterministic thresholds using a fresh, empty owner heap.
 * RU: Проверить детерминированные пороги на новой пустой куче владельца. */
bool native_hint(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    int collected = -1;
    unsigned long reclaimed = 999;
    unsigned long live = 0;
    const bool ready = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_gc_mode(context, 100) == FVM_OK && fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_gc_object_count(context, &live) == FVM_OK && live < 100;
    bool ok = ready && fvm_gc_collect_if_imminent(0, 0, &collected, &reclaimed) == FVM_INVALID_ARGUMENT &&
        collected == -1 && reclaimed == 999 && allocate(context, 30) &&
        fvm_gc_collect_if_imminent(context, 0.75, &collected, &reclaimed) == FVM_OK &&
        !collected && !reclaimed &&
        fvm_gc_collect_if_imminent(context, -1, &collected, &reclaimed) == FVM_OK &&
        collected && reclaimed >= 30 &&
        fvm_gc_collect_if_imminent(context, 0, &collected, &reclaimed) == FVM_OK &&
        !collected && !reclaimed && allocate(context, 80) &&
        fvm_gc_collect_if_imminent(context, 1.5, &collected, &reclaimed) == FVM_OK &&
        !collected && !reclaimed &&
        fvm_gc_collect_if_imminent(context, std::numeric_limits<double>::quiet_NaN(), &collected, &reclaimed) ==
            FVM_OK && collected && reclaimed >= 80 &&
        allocate(context, 30) && fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK &&
        fvm_gc_collect_if_imminent(context, 0, &collected, &reclaimed) == FVM_OK && !collected &&
        fvm_gc_mode(context, 100) == FVM_OK;
    if (ok)
    {
        FVM_NativeCallGuard guard(context);
        ok = fvm_gc_collect_if_imminent(context, 0, &collected, &reclaimed) == FVM_OK &&
            !collected && !reclaimed;
    }
    ok = ok && fvm_gc_collect_if_imminent(context, 0, &collected, &reclaimed) == FVM_OK &&
        collected && reclaimed >= 30;
    std::printf("GCHint host thresholds, normalization, suspension and native barrier: %s\n",
        ok ? "PASS" : "FAIL");
    fvm_context_destroy(context);
    return ok;
}


/* EN: Execute film in a fresh context with mode and profile; compare expected
 * trace, collect managed values and require native JIT or interpreter counters.
 * runtime and inputs are borrowed; context is always destroyed.
 * RU: Исполнить film в новом контексте с mode и profile; сверить expected,
 * собрать управляемые значения и проверить счётчики JIT или интерпретатора.
 * runtime и входы заимствованы; контекст всегда уничтожается. */
bool run(FVM_Runtime *runtime, const Bytes &film, FVM_AVM2ApiProfile profile,
    FVM_ExecutionMode mode, const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    Trace output;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ready = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result played = ready ? first_frame(film, output, context) : FVM_ERROR;
    const bool ok = ready && played == FVM_OK && output.lines == expected &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    std::printf("GCHint SWF %u profile %d engine %d: %s native=%lu\n",
        static_cast<unsigned int>(film[3]), profile, mode, ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0));
    if (!ok)
    {
        std::fprintf(stderr, "ready=%d result=%d, expected %lu lines\n",
            ready, played, static_cast<unsigned long>(expected.size()));
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Standard ASC runner argv (--reference, FWS13, trace, ticks=1).
 * Return 77 when the independent compile is not configured, otherwise test
 * byte-identical ABC in SWF12 and SWF13 with all profile selections.
 * RU: Стандартный argv раннера ASC (--reference, FWS13, trace, ticks=1).
 * Вернуть 77 без независимой сборки; иначе проверить те же ABC в SWF12
 * и SWF13 со всеми вариантами профиля. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    if (argc != 5 || std::strcmp(argv[1], "--reference") ||
        std::strcmp(argv[4], "1"))
    {
        return EXIT_FAILURE;
    }
    Bytes film = read_file(argv[2]);
    std::ifstream reference(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(reference, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || film[0] != 'F' || film[3] != 13 || expected.empty() ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1, FVM_AVM2_API_FP10_2,
        FVM_AVM2_API_FP10_3, FVM_AVM2_API_FP11_0};
    const std::vector<std::string> hidden(1, "hidden");
    bool ok = native_hint(runtime);
    for (unsigned char version = 12; version <= 13; ++version)
    {
        film[3] = version;
        for (size_t i = 0; i < sizeof(profiles) / sizeof(*profiles); ++i)
        {
            const bool visible = version == 13 &&
                (profiles[i] == FVM_AVM2_API_AUTO || profiles[i] == FVM_AVM2_API_FP11_0);
            const std::vector<std::string> &lines = visible ? expected : hidden;
            ok = run(runtime, film, profiles[i], FVM_EXECUTION_INTERPRETER, lines) && ok;
            ok = run(runtime, film, profiles[i], FVM_EXECUTION_JIT, lines) && ok;
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

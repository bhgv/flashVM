/* Copyright (c) 2026 bhgv
 * EN: Keep the declaring SWF version in each independent AVM2 plan.
 * RU: Сохранять версию объявляющего SWF в каждом независимом плане AVM2.
 */
#include "avm2_fixture.hpp"
#include "../src/core/runtime.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "../src/avm2/builtin_version.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

/* EN: One verified initializer, identical bytecode in all tested container versions.
 * RU: Один проверенный инициализатор, одинаковый байткод для всех проверяемых версий. */
Bytes image(unsigned char version)
{
    const unsigned char code[] = {
        16, 0, 46, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0,
        1, 0, 1, 1, 0, 1, 1, 0x47, 0, 0
    };
    return movie(Bytes(code, code + sizeof(code)), 0, false, version);
}


/* EN: Borrow the declaring plan while the clip is rooted.
 * RU: Заимствовать план объявления, пока клип удерживается. */
const FVM_AVM2Movie *plan(FVM_Object *clip)
{
    return clip ? fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object)) : 0;
}


/* EN: Independent expected matrix, indexed by requested profile and SWF.
 * RU: Независимая матрица ожидаемых уровней, по профилю и версии SWF. */
const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
    FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1, FVM_AVM2_API_FP10_2, FVM_AVM2_API_FP10_3,
    FVM_AVM2_API_FP11_0, FVM_AVM2_API_FP11_1, FVM_AVM2_API_FP11_2,
    FVM_AVM2_API_FP11_3, FVM_AVM2_API_FP11_4, FVM_AVM2_API_FP11_5,
    FVM_AVM2_API_FP11_6, FVM_AVM2_API_FP11_7, FVM_AVM2_API_FP11_8,
    FVM_AVM2_API_FP11_9, FVM_AVM2_API_FP12, FVM_AVM2_API_FP13, FVM_AVM2_API_FP14, FVM_AVM2_API_FP15, FVM_AVM2_API_FP16, FVM_AVM2_API_FP17, FVM_AVM2_API_FP18, FVM_AVM2_API_FP19, FVM_AVM2_API_FP20, FVM_AVM2_API_FP21, FVM_AVM2_API_FP22, FVM_AVM2_API_FP23, FVM_AVM2_API_FP24, FVM_AVM2_API_FP25, FVM_AVM2_API_FP26, FVM_AVM2_API_FP27, FVM_AVM2_API_FP28, FVM_AVM2_API_FP29, FVM_AVM2_API_FP30, FVM_AVM2_API_FP31, FVM_AVM2_API_FP32};
const unsigned int expected[37][35] = {
    {900,1000,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2500,2600,2700,2800,2900,3000,3100,3200},
    {900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900,900},
    {900,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000,1000},
    {900,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001,1001},
    {900,1001,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002,1002},
    {900,1001,1002,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003,1003},
    {900,1001,1002,1003,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100,1100},
    {900,1001,1002,1003,1100,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101,1101},
    {900,1001,1002,1003,1100,1101,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102,1102},
    {900,1001,1002,1003,1100,1101,1102,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103,1103},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104,1104},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105,1105},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106,1106},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107,1107},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108,1108},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109,1109},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200,1200},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300,1300},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1400,1400,1400,1400,1400,1400,1400,1400,1400,1400,1400,1400,1400,1400,1400,1400,1400,1400},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1500,1500,1500,1500,1500,1500,1500,1500,1500,1500,1500,1500,1500,1500,1500,1500,1500},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1600,1600,1600,1600,1600,1600,1600,1600,1600,1600,1600,1600,1600,1600,1600,1600},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1700,1700,1700,1700,1700,1700,1700,1700,1700,1700,1700,1700,1700,1700,1700},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1800,1800,1800,1800,1800,1800,1800,1800,1800,1800,1800,1800,1800,1800},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,1900,1900,1900,1900,1900,1900,1900,1900,1900,1900,1900,1900,1900},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2100,2100,2100,2100,2100,2100,2100,2100,2100,2100,2100},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2200,2200,2200,2200,2200,2200,2200,2200,2200,2200},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2300,2300,2300,2300,2300,2300,2300,2300,2300},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2400,2400,2400,2400,2400,2400,2400,2400},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2500,2500,2500,2500,2500,2500,2500,2500},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2500,2600,2600,2600,2600,2600,2600,2600},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2500,2600,2700,2700,2700,2700,2700,2700},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2500,2600,2700,2800,2800,2800,2800,2800},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2500,2600,2700,2800,2900,2900,2900,2900},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2500,2600,2700,2800,2900,3000,3000,3000},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2500,2600,2700,2800,2900,3000,3100,3100},
    {900,1001,1002,1003,1100,1101,1102,1103,1104,1105,1106,1107,1108,1109,1200,1300,1400,1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2500,2600,2700,2800,2900,3000,3100,3200}
};


/* EN: Reject a later unimplemented container and a new-version AVM1 movie.
 * Neither failure may replace the active movie or its domain.
 * RU: Отклонить будущий контейнер и AVM1 в новой версии.
 * Ни одна ошибка не должна подменять активный фильм или домен. */
bool rejection(FVM_Context *context, FVM_Object *root, unsigned char version)
{
    const Bytes future = image(44);
    Bytes legacy = image(version);
    legacy.resize(14);
    const unsigned char attributes[] = {0, 0, 0, 0};
    tag(legacy, 69, attributes, sizeof(attributes));
    tag(legacy, 1);
    tag(legacy, 0);
    legacy[4] = static_cast<unsigned char>(legacy.size());
    legacy[5] = legacy[6] = legacy[7] = 0;
    Bytes malformed = image(version);
    malformed.pop_back(); // Counted body truncated / Усечённое тело.
    Bytes unsupported = image(version);
    unsupported.resize(unsupported.size()-2);
    tag(unsupported, 1022);
    tag(unsupported, 0);
    unsupported[4] = static_cast<unsigned char>(unsupported.size());
    Bytes new_abc = image(version);
    // Find the ABC version signature uniquely in this small fixture / Версия ABC.
    for (size_t i = 14; i+3 < new_abc.size(); ++i)
    {
        if (new_abc[i] == 16 && !new_abc[i+1] && new_abc[i+2] == 46 && !new_abc[i+3])
        {
            new_abc[i+2] = 47;
            break;
        }
    }
    FVM_Object *current = 0;
    const FVM_AVM2Movie *before = plan(root);
    return fvm_load_memory(context, &future[0], future.size()) == FVM_UNSUPPORTED &&
        fvm_load_memory(context, &legacy[0], legacy.size()) == FVM_UNSUPPORTED &&
        fvm_load_memory(context, &malformed[0], malformed.size()) == FVM_INVALID_ARGUMENT &&
        fvm_load_memory(context, &unsupported[0], unsupported.size()) == FVM_UNSUPPORTED &&
        fvm_load_memory(context, &new_abc[0], new_abc.size()) == FVM_UNSUPPORTED &&
        fvm_swf_root(context, &current) == FVM_OK && current == root &&
        plan(root) == before;
}


/* EN: Load the other version into an independent clip; verify plan identity
 * and source version before and after executing both initializers and collecting.
 * RU: Загрузить другую версию отдельно; проверить план и его версию до и
 * после исполнения обоих инициализаторов и сборки мусора. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, unsigned char first, unsigned char second, size_t selection)
{
    const FVM_AVM2ApiProfile profile = profiles[selection];
    const Bytes main = image(first), nested = image(second);
    FVM_Context *context = 0;
    FVM_Object *root = 0, *detached = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    FVM_AVM2ApiProfile selected = FVM_AVM2_API_FP9;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == FVM_AVM2_API_AUTO &&
        fvm_context_set_avm2_api_profile(context, static_cast<FVM_AVM2ApiProfile>(3300)) == FVM_INVALID_ARGUMENT &&
        fvm_context_set_avm2_api_profile(context, static_cast<FVM_AVM2ApiProfile>(1110)) == FVM_INVALID_ARGUMENT &&
        fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == FVM_AVM2_API_AUTO &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_load_memory(context, &main[0], main.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        fvm_movieclip_load_swf(context, &nested[0], nested.size(), "other", &detached) == FVM_OK &&
        fvm_gc_pin(context, detached) == FVM_OK;
    if (ok)
    {
        const FVM_AVM2Movie *a = plan(root), *b = plan(detached);
        ok = a && b && a != b && a->swf_version == first && b->swf_version == second &&
            a->api_profile == profile && b->api_profile == profile &&
            fvm_avm2::native_api_level(a->swf_version, a->api_profile) == expected[selection][first - 9] &&
            fvm_avm2::native_api_level(b->swf_version, b->api_profile) == expected[selection][second - 9] &&
            fvm_avm2::native_version_allowed(fvm_avm2::NativeStandardWorker, first, profile) ==
                (expected[selection][first - 9] >= 1104) &&
            fvm_avm2::native_version_allowed(fvm_avm2::NativeStandardMessageChannel, second, profile) ==
                (expected[selection][second - 9] >= 1104) &&
            fvm_avm2::native_version_allowed(fvm_avm2::NativeAudioDeviceManager, first, profile) ==
                (expected[selection][first - 9] >= 2700) &&
            fvm_avm2::native_version_allowed(fvm_avm2::NativeAudioOutputChangeEvent, second, profile) ==
                (expected[selection][second - 9] >= 2700) &&
            fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_AUTO) == FVM_INVALID_ARGUMENT &&
            fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == profile &&
            fvm_movieclip_advance(context, root, 1) == FVM_OK &&
            fvm_movieclip_advance(context, detached, 1) == FVM_OK &&
            fvm_gc_collect(context, 0) == FVM_OK &&
            plan(root) == a && plan(detached) == b &&
            a->swf_version == first && b->swf_version == second &&
            a->api_profile == profile && b->api_profile == profile &&
            (first != second || first < 39 || rejection(context, root, first)) &&
            fvm_execution_get_stats(context, &stats) == FVM_OK;
        if (ok)
        {
            ok = mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                stats.native_entries == 2 && stats.fallbacks == 0 : stats.interpreter_entries == 2;
        }
        fvm_gc_unpin(context, detached);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Execute one linker-authored on-disk fixture using both execution modes.
 * RU: Исполнить созданный линкером временный образ в обоих режимах. */
bool linked(FVM_Runtime *runtime, const Bytes &bytes, FVM_ExecutionMode mode)
{
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    bool ok = bytes.size() >= 8 && bytes[3] >= 9 && bytes[3] <= 43 &&
        fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_load_memory(context, &bytes[0], bytes.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        plan(root) && plan(root)->swf_version == bytes[3] &&
        fvm_avm2::native_api_level(plan(root)->swf_version, plan(root)->api_profile) ==
            expected[0][bytes[3]-9] &&
        fvm_movieclip_advance(context, root, 1) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK;
    if (ok)
    {
        ok = mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries == 1 && stats.fallbacks == 0 : stats.interpreter_entries == 1;
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Verify mixed version domains in both engines and both loading orders.
 * RU: Проверить смешанные версии доменов в обоих движках и порядках загрузки. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool ok = true;
    if (argc > 1)
    {
        ok = argc >= 3 && !std::strcmp(argv[1], "--linked");
        for (int i = 2; i < argc && ok; ++i)
        {
            std::ifstream input(argv[i], std::ios::binary);
            const Bytes bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
            ok = linked(runtime, bytes, FVM_EXECUTION_INTERPRETER) &&
                linked(runtime, bytes, FVM_EXECUTION_JIT);
            if (!ok)
            {
                std::fprintf(stderr, "Linked fixture failed: %s\n", argv[i]);
            }
        }
        fvm_runtime_destroy(runtime);
        if (ok)
        {
            std::printf("PASS %d linker files in both engines\n", argc-2);
        }
        return ok ? 0 : 1;
    }
    for (size_t i = 0; i < sizeof(profiles) / sizeof(profiles[0]) && ok; ++i)
    {
        for (unsigned char first = 9; first <= 43 && ok; ++first)
        {
            for (unsigned char second = 9; second <= 43 && ok; ++second)
            {
                ok = run(runtime, FVM_EXECUTION_INTERPRETER, first, second, i) &&
                    run(runtime, FVM_EXECUTION_JIT, first, second, i);
                if (!ok)
                {
                    std::fprintf(stderr, "root=%u nested=%u requested=%d\n",
                        unsigned(first), unsigned(second), int(profiles[i]));
                }
            }
        }
    }
    fvm_runtime_destroy(runtime);
    if (!ok)
    {
        std::fputs("AVM2 declaring container version was not retained\n", stderr);
        return 1;
    }
    std::puts("PASS 90650 SWF 9-43 independent-plan cases in interpreter and requested JIT");
    std::printf("Native JIT available: %d\n", fvm_jit_available() ? 1 : 0);
    return 0;
}

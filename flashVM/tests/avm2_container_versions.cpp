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

namespace
{
using namespace avm2_test;

/* EN: One verified initializer, identical bytecode in both container versions.
 * RU: Один проверенный инициализатор, одинаковый байткод для обеих версий. */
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


/* EN: Load the other version into an independent clip; verify plan identity
 * and source version before and after executing both initializers and collecting.
 * RU: Загрузить другую версию отдельно; проверить план и его версию до и
 * после исполнения обоих инициализаторов и сборки мусора. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, unsigned char first, FVM_AVM2ApiProfile profile)
{
    const unsigned char second = first == 9 ? 10 : 9;
    const Bytes main = image(first), nested = image(second);
    FVM_Context *context = 0;
    FVM_Object *root = 0, *detached = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    FVM_AVM2ApiProfile selected = FVM_AVM2_API_FP9;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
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
            fvm_avm2::native_api_level(a->swf_version, a->api_profile) ==
                (first == 9 || profile == FVM_AVM2_API_FP9 ? FVM_AVM2_API_FP9 :
                profile == FVM_AVM2_API_FP10_1 ? FVM_AVM2_API_FP10_1 : FVM_AVM2_API_FP10_0) &&
            fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_AUTO) == FVM_INVALID_ARGUMENT &&
            fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == profile &&
            fvm_movieclip_advance(context, root, 1) == FVM_OK &&
            fvm_movieclip_advance(context, detached, 1) == FVM_OK &&
            fvm_gc_collect(context, 0) == FVM_OK &&
            plan(root) == a && plan(detached) == b &&
            a->swf_version == first && b->swf_version == second &&
            a->api_profile == profile && b->api_profile == profile &&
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
}


/* EN: Verify mixed version domains in both engines and both loading orders.
 * RU: Проверить смешанные версии доменов в обоих движках и порядках загрузки. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1};
    bool ok = true;
    for (size_t i = 0; i < sizeof(profiles) / sizeof(profiles[0]) && ok; ++i)
    {
        ok = run(runtime, FVM_EXECUTION_INTERPRETER, 9, profiles[i]) &&
            run(runtime, FVM_EXECUTION_JIT, 9, profiles[i]) &&
            run(runtime, FVM_EXECUTION_INTERPRETER, 10, profiles[i]) &&
            run(runtime, FVM_EXECUTION_JIT, 10, profiles[i]);
    }
    fvm_runtime_destroy(runtime);
    if (!ok)
    {
        std::fputs("AVM2 declaring container version was not retained\n", stderr);
        return 1;
    }
    std::puts("PASS 16 mixed SWF 9/10 profile cases in interpreter and JIT");
    return 0;
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Explicit AIR roots, retained profiles, format isolation and failed replacement.
 * RU: Явные корни AIR, сохранение профилей, изоляция форматов и отказ замены.
 */
#include "avm2_fixture.hpp"
#include "flashvm/air.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../external/lzma/encode.h"
#include "../src/core/runtime.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/builtin_version.hpp"
#include "zlib.h"
#include <cstdio>

namespace
{
using namespace avm2_test;

#define REQUIRE(test) do { if (!(test)) { std::fprintf(stderr, "AIR %d: %s\n", __LINE__, #test); return false; } } while (0)

/* EN: An ordinary AVM2 script and an explicit unknown revision.
 * RU: Обычный скрипт AVM2 и явная неподдерживаемая версия. */
Bytes build(unsigned char version, unsigned char major)
{
    const unsigned char code[] = {16,0,major,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,
        1,0,1,1,0,1,1,0x47,0,0};
    return movie(Bytes(code, code + sizeof(code)), 0, false, version);
}


/* EN: Encode one real zlib or raw LZMA payload using the build's codecs.
 * RU: Кодировать настоящее тело zlib либо LZMA кодеками сборки. */
Bytes encode(const Bytes &plain, char format)
{
    if (format == 'F')
    {
        return plain;
    }
    Bytes bytes(plain.begin(), plain.begin() + 8);
    bytes[0] = format;
    bytes.resize(1024);
    if (format == 'C')
    {
        uLongf size = bytes.size() - 8;
        if (compress2(&bytes[8], &size, &plain[8], plain.size() - 8, Z_BEST_SPEED) != Z_OK)
        {
            return Bytes();
        }
        bytes.resize(size + 8);
    }
    else
    {
        size_t size = bytes.size() - 17;
        if (fvm_lzma_encode(&bytes[12], &plain[8], plain.size() - 8, &bytes[17], &size,
            FVM_SWF_DEFAULT_LIMIT, 0, 0) != FVM_OK)
        {
            return Bytes();
        }
        for (size_t i = 0; i < 4; ++i)
        {
            bytes[8 + i] = static_cast<unsigned char>(size >> (8 * i));
        }
        bytes.resize(size + 17);
    }
    return bytes;
}


/* [GC:] EN: Test the independent container, ABC, API and host policy gates.
 * RU: Проверить отдельные границы контейнера, ABC, API и политики хоста. */
bool run(FVM_Context *context, FVM_AIRProfile profile, unsigned char version, char format,
    FVM_ExecutionMode mode, FVM_AVM2ApiProfile cap)
{
    const Bytes plain = build(version, 46);
    const Bytes bytes = encode(plain, format);
    REQUIRE(!bytes.empty());
    const unsigned char *data = &bytes[0];
    const size_t size = bytes.size();
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    info.version = 123;
    REQUIRE(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    REQUIRE(fvm_context_set_avm2_api_profile(context, cap) == FVM_OK);
    REQUIRE(fvm_swf_inspect(data, size, &info) == FVM_UNSUPPORTED);
    REQUIRE(fvm_load_memory(context, data, size) == FVM_UNSUPPORTED);
    REQUIRE(fvm_air_inspect(profile, data, size, 0, &info) == FVM_INVALID_ARGUMENT);
    REQUIRE(fvm_air_inspect(profile, data, size, 16, &info) == FVM_OUT_OF_MEMORY);
    REQUIRE(fvm_air_inspect(profile, data, size - 1, FVM_SWF_DEFAULT_LIMIT, &info) == FVM_INVALID_ARGUMENT);
    REQUIRE(fvm_air_inspect(static_cast<FVM_AIRProfile>(0), data, size, 100000, &info) == FVM_INVALID_ARGUMENT);
    REQUIRE(info.version == 123);
    REQUIRE(fvm_air_inspect(profile, data, size, FVM_SWF_DEFAULT_LIMIT, &info) == FVM_OK);
    REQUIRE(info.version == version && info.frame_count == 1 && info.declared_length == plain.size());
    REQUIRE(fvm_air_load_memory(context, profile, data, size) == FVM_OK);
    REQUIRE(fvm_standard_install(context) == FVM_OK);
    FVM_Object *root = 0;
    REQUIRE(fvm_swf_root(context, &root) == FVM_OK);
    REQUIRE(fvm_movieclip_advance(context, root, 1) == FVM_OK);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    REQUIRE(fvm_execution_get_stats(context, &stats) == FVM_OK);
    REQUIRE(mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
        stats.native_entries == 1 && !stats.fallbacks : stats.interpreter_entries == 1);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    REQUIRE(plan && plan->swf_version == version && plan->api_profile == cap);
    REQUIRE(fvm_avm2::native_api_level(plan->swf_version, plan->api_profile) ==
        (cap == FVM_AVM2_API_AUTO ? FVM_AVM2_API_FP32 : cap));
    FVM_Object *child = 0;
    REQUIRE(fvm_movieclip_load_swf(context, data, size, "air", &child) == FVM_UNSUPPORTED);
    for (unsigned char candidate = 43; candidate <= 52; ++candidate)
    {
        if (candidate == version)
        {
            continue;
        }
        Bytes other = bytes;
        other[3] = candidate;
        REQUIRE(fvm_air_inspect(profile, &other[0], size, FVM_SWF_DEFAULT_LIMIT, &info) == FVM_UNSUPPORTED);
        REQUIRE(fvm_air_load_memory(context, profile, &other[0], size) == FVM_UNSUPPORTED);
    }
    const Bytes unsupported = encode(build(version, 47), format);
    REQUIRE(!unsupported.empty());
    REQUIRE(fvm_air_load_memory(context, profile, &unsupported[0], unsupported.size()) == FVM_UNSUPPORTED);
    REQUIRE(fvm_air_load_memory(context, profile, data, size - 1) == FVM_INVALID_ARGUMENT);
    REQUIRE(fvm_gc_collect(context, 0) == FVM_OK);
    FVM_Object *same = 0;
    REQUIRE(fvm_swf_root(context, &same) == FVM_OK && same == root);
    REQUIRE(fvm_swf_info(context, &info) == FVM_OK && info.version == version);
    const Bytes player = build(43, 46);
    REQUIRE(fvm_movieclip_load_swf(context, &player[0], player.size(), "player", &child) == FVM_OK);
    REQUIRE(fvm_movieclip_advance(context, child, 1) == FVM_OK);
    REQUIRE(fvm_load_memory(context, &player[0], player.size()) == FVM_OK);
    REQUIRE(fvm_swf_info(context, &info) == FVM_OK && info.version == 43);
    REQUIRE(fvm_load_memory(context, data, size) == FVM_UNSUPPORTED);
    return true;
}
}


/* EN: Run the complete cross product. RU: Проверить все сочетания. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const FVM_AIRProfile profiles[] = {FVM_AIR_33_1, FVM_AIR_50, FVM_AIR_51};
    const unsigned char versions[] = {44, 50, 51};
    const char formats[] = {'F', 'C', 'Z'};
    bool ok = true;
    unsigned int cases = 0;
    for (size_t i = 0; i < 3 && ok; ++i)
    {
        for (size_t j = 0; j < 3 && ok; ++j)
        {
            for (size_t k = 0; k < 4 && ok; ++k)
            {
                FVM_Context *context = 0;
                ok = fvm_context_create(runtime, &context) == FVM_OK &&
                    run(context, profiles[i], versions[i], formats[j],
                        k % 2 ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER,
                        k < 2 ? FVM_AVM2_API_AUTO : FVM_AVM2_API_FP26);
                fvm_context_destroy(context);
                ++cases;
            }
        }
    }
    fvm_runtime_destroy(runtime);
    std::printf("AIR profiles %u combinations %s (JIT %d)\n", cases, ok ? "PASS" : "FAIL", fvm_jit_available());
    return ok ? 0 : 1;
}

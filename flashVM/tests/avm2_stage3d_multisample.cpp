/* Copyright (c) 2026 bhgv
 * EN: Real ASC SWF13 sample coverage, resolved front and exact D24S8.
 * RU: Настоящее ASC SWF13, покрытие проб, разрешённая front и точная D24S8.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include "flashvm/graphics_depth.h"
#include "flashvm/graphics_multisample.h"
#include "../src/avm2/stage3d_objects.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Check both resolved color and independently preserved sample depth/stencil.
 * RU: Проверить разрешённый цвет и независимую глубину/stencil каждой пробы. */
bool frame(FVM_Context *context, unsigned int samples, unsigned long serial)
{
    const unsigned char expected[] = {255,0,0,255, 128,128,0,255, 128,128,0,255, 0,255,0,255};
    const unsigned char near_sample[] = {0,0,0x40,11};
    const unsigned char far_sample[] = {255,255,0xbf,19};
    unsigned char rgba[sizeof(expected)];
    unsigned char depth[128];
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, 0);
    if (fvm_stage3d_info(context, 0, &info) != FVM_OK ||
        info.width != 2 || info.height != 2 || info.present_id != serial ||
        fvm_graphics_device_reference_samples(device) != samples ||
        fvm_stage3d_readback(context, 0, rgba, sizeof(rgba)) != FVM_OK ||
        std::memcmp(rgba, expected, sizeof(expected)) ||
        fvm_graphics_device_read_reference_depth(device, depth, 16U * samples) != FVM_OK)
    {
        return false;
    }
    for (unsigned int p = 0; p < 4; ++p)
    {
        for (unsigned int s = 0; s < samples; ++s)
        {
            const bool covered = samples == 2U ? s == 0U : samples == 4U ? s == 0U || s == 2U :
                s == 0U || s == 1U || s == 3U || s == 5U;
            const bool near = p == 0 || (p != 3 && covered);
            if (std::memcmp(depth + (p * samples + s) * 4U, near ? near_sample : far_sample, 4))
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Execute independent owner events across explicit traced-string GC.
 * RU: Выполнить отдельные события владельца между явными GC строк. */
bool run(FVM_Runtime *runtime, const Bytes &film, FVM_AVM2ApiProfile profile,
    FVM_ExecutionMode mode, const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    Trace output;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        first_frame(film, output, context) == FVM_OK && output.lines.size() == 1 &&
        fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        output.lines.size() == 2 && frame(context, 2, 1) &&
        fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        output.lines.size() == 3 && frame(context, 4, 2) &&
        fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        output.lines == expected && frame(context, 8, 3) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    std::printf("Stage3DMultisample profile %d engine %d: %s native=%lu fallback=%lu\n",
        profile, mode, ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0),
        static_cast<unsigned long>(ok ? stats.fallbacks : 0));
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


/* EN: Same ASC reference runner protocol as the Stage3D draw regression.
 * RU: Протокол эталонного ASC runner как в регрессии Stage3D draw. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    if (argc != 5 || std::strcmp(argv[1], "--reference") || std::strcmp(argv[4], "1"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    Bytes film(start, std::istreambuf_iterator<char>());
    std::ifstream reference(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(reference, line))
    {
        expected.push_back(line);
    }
    if (film.size() < 8 || film[0] != 'F' || film[3] != 13 || expected.size() != 4)
    {
        return EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP11_0};
    bool ok = true;
    for (size_t i = 0; i < sizeof(profiles) / sizeof(*profiles); ++i)
    {
        ok = run(runtime, film, profiles[i], FVM_EXECUTION_INTERPRETER, expected) && ok;
        if (fvm_jit_available())
        {
            ok = run(runtime, film, profiles[i], FVM_EXECUTION_JIT, expected) && ok;
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

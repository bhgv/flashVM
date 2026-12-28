/* Copyright (c) 2026 bhgv
 * EN: Real ASC SWF13 legacy ATF upload and exact indexed front.
 * RU: Настоящее ASC SWF13, загрузка старого ATF и точный front.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Check all four presented pixels are opaque PVRTC blue after DXT1 and ETC1.
 * RU: Проверить все четыре показанных пикселя синего PVRTC после DXT1 и ETC1. */
bool frame(FVM_Context *context)
{
    const unsigned char expected[] = {0,0,255,255, 0,0,255,255, 0,0,255,255, 0,0,255,255};
    unsigned char rgba[sizeof(expected)];
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    return fvm_stage3d_info(context, 0, &info) == FVM_OK &&
        info.width == 2 && info.height == 2 && info.present_id == 3 &&
        fvm_stage3d_readback(context, 0, rgba, sizeof(rgba)) == FVM_OK &&
        !std::memcmp(rgba, expected, sizeof(expected));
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
        output.lines == expected && frame(context) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    std::printf("Stage3DAtf profile %d engine %d: %s native=%lu fallback=%lu\n",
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

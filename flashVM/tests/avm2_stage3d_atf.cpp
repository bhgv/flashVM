/* Copyright (c) 2026 bhgv
 * EN: Execute an in-memory SWF13 or a supplied ASC movie. Check its ATF uploads and exact presented pixels.
 * RU: Исполнить SWF13 из памяти или переданный SWF из ASC. Проверить загрузку ATF и точные пиксели кадра.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include "../src/avm2/opcodes.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

#include "avm2_stage3d_atf_film.inc"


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


/* EN: Run the local guest without arguments. With --reference SWF TRACE 1,
 * read both external files. Return success only if all profiles and engines pass.
 * RU: Без аргументов исполнить локальный пример. С --reference SWF TRACE 1
 * прочитать оба внешних файла. Требовать успеха всех профилей и движков. */
int main(int argc, char **argv)
{
    Bytes film;
    std::vector<std::string> expected;
    if (argc == 1)
    {
        /* EN: Mirror examples/actionscript/swf13_stage3d_atf/Stage3DAtfMovie.trace.txt.
         * RU: Ожидания из examples/actionscript/swf13_stage3d_atf/Stage3DAtfMovie.trace.txt. */
        film = atf_guest::build();
        expected.push_back("pending true");
        expected.push_back("atf 7 1 1 true");
        expected.push_back("etc 1 true");
        expected.push_back("pvrtc 1 1 true");
    }
    else if (argc == 5 && !std::strcmp(argv[1], "--reference") && !std::strcmp(argv[4], "1"))
    {
        std::ifstream input(argv[2], std::ios::binary);
        std::ifstream reference(argv[3]);
        if (!input || !reference)
        {
            std::fputs("Cannot open Stage3D ATF movie or reference trace\n", stderr);
            return EXIT_FAILURE;
        }
        const std::istreambuf_iterator<char> start(input);
        film.assign(start, std::istreambuf_iterator<char>());
        std::string line;
        while (std::getline(reference, line))
        {
            expected.push_back(line);
        }
    }
    else
    {
        std::fputs("Expected no arguments or --reference SWF TRACE 1\n", stderr);
        return EXIT_FAILURE;
    }
    if (film.size() < 8 || film[0] != 'F' || film[1] != 'W' || film[2] != 'S' ||
        film[3] != 13 || expected.size() != 4)
    {
        std::fputs("Expected an uncompressed SWF13 and four ATF trace lines\n", stderr);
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

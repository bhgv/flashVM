/* Copyright (c) 2026 bhgv
 * EN: Execute source MouseCursorData and inspect frame copies after GC.
 * RU: Выполнить исходный MouseCursorData и проверить копии кадров после GC.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/cursor_image.h"
#include "flashvm/gc.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Both native engines must reach the same registry, with strict profile gates.
 * RU: Оба движка должны использовать общий реестр при строгой версионности. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &film, FVM_AVM2ApiProfile profile)
{
    const bool present = film[3] >= 11 &&
        (profile == FVM_AVM2_API_AUTO || profile >= FVM_AVM2_API_FP10_2);
    FVM_Context *context = 0;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    Trace output;
    const FVM_Result result = ok ? first_frame(film, output, context) : FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    FVM_CursorImageInfo info;
    info.struct_size = sizeof(info);
    ok = ok && fvm_execution_get_stats(context, &stats) == FVM_OK;
    if (!present)
    {
        ok = ok && result == FVM_UNSUPPORTED && output.lines.empty() &&
            !stats.native_entries && !stats.interpreter_entries &&
            fvm_input_get_cursor_image(context, &info) == FVM_NOT_FOUND;
    }
    else
    {
        const char *const lines[] = {
            "class flash.ui::MouseCursorData", "defaults true 0 0 0",
            "type 1034", "preserved true", "selected demo", "hotspot 2008 demo",
            "removed auto", "unavailable 2008", "after mutation final"
        };
        std::vector<std::string> expected(lines, lines + sizeof(lines) / sizeof(*lines));
        ok = ok && result == FVM_OK && output.lines == expected &&
            (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries) &&
            fvm_gc_collect(context, 0) == FVM_OK &&
            fvm_input_get_cursor_image(context, &info) == FVM_OK &&
            info.width == 2 && info.height == 2 && info.frame_count == 2 &&
            info.hotspot_x == 1 && info.hotspot_y == 0 && info.frame_rate == 12.5 &&
            info.frame_bytes == 16;
        unsigned char pixel[16];
        const unsigned char expected_pixels[2][4] = {{0x22, 0x33, 0x44, 0x11}, {0x44, 0x55, 0x66, 0xaa}};
        for (unsigned int i = 0; ok && i < 2; ++i)
        {
            ok = fvm_input_copy_cursor_frame(context, info.revision, i, pixel, sizeof(pixel)) == FVM_OK;
            for (size_t j = 0; ok && j < sizeof(pixel); ++j)
            {
                ok = pixel[j] == expected_pixels[i][j % 4];
            }
        }
        char name[16];
        size_t length = 0;
        ok = ok && fvm_input_get_cursor_name(context, name, sizeof(name), &length) == FVM_OK &&
            length == 5 && std::string(name) == "final";
    }
    std::printf("CursorData SWF %u profile %d mode %d: %s native=%lu\n",
        unsigned(film[3]), int(profile), int(mode), ok ? "PASS" : "FAIL",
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
        ok = run(runtime, FVM_EXECUTION_INTERPRETER, film, profiles[i]) && ok;
        ok = run(runtime, FVM_EXECUTION_JIT, film, profiles[i]) && ok;
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* Copyright (c) 2026 bhgv
 * EN: Real ASC SWF draw through both engines, GC and exact native pixels.
 * RU: Настоящее ASC SWF-рисование обоими движками, GC и точные пиксели.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include "flashvm/graphics_depth.h"
#include "../src/avm2/stage3d_objects.hpp"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Confirm the front image and presentation serial, not only AS3 trace.
 * RU: Проверить front и номер вывода, не только AS3 trace. */
bool pixel(FVM_Context *context, unsigned char red, unsigned char green, unsigned char blue, unsigned long serial, unsigned char alpha = 255)
{
    const unsigned char expected[] = {red,green,blue,alpha, 0,0,255,255, 0,0,255,255, 0,0,255,255};
    unsigned char pixels[sizeof(expected)];
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    const bool ready = fvm_stage3d_info(context, 0, &info) == FVM_OK &&
        info.width == 2 && info.height == 2 && info.present_id == serial &&
        fvm_stage3d_readback(context, 0, pixels, sizeof(pixels)) == FVM_OK;
    if (!ready)
    {
        std::fprintf(stderr, "Stage3DDraw: cannot read presentation %lu\n", serial);
        return false;
    }
    if (std::memcmp(pixels, expected, sizeof(expected)) != 0)
    {
        for (size_t i = 0; i < sizeof(expected); ++i)
        {
            if (pixels[i] != expected[i])
            {
                std::fprintf(stderr, "Stage3DDraw presentation %lu byte %lu: expected %u actual %u\n",
                    serial, static_cast<unsigned long>(i), static_cast<unsigned int>(expected[i]),
                    static_cast<unsigned int>(pixels[i]));
            }
        }
        return false;
    }
    return true;
}


/* EN: D24S8 is an owner-local back attachment, not part of RGBA readback.
 * RU: D24S8 — локальная back-поверхность, не часть RGBA readback. */
bool depth(FVM_Context *context, unsigned char first, unsigned char rest)
{
    const unsigned char expected[] = {0,0,0x40,first, 255,255,255,rest, 255,255,255,rest, 255,255,255,rest};
    unsigned char actual[sizeof(expected)];
    if (fvm_graphics_device_read_reference_depth(fvm_avm2::stage3d_device(context, 0),
        actual, sizeof(actual)) != FVM_OK)
    {
        std::fprintf(stderr, "Stage3DDraw: cannot read D24S8\n");
        return false;
    }
    if (std::memcmp(expected, actual, sizeof(expected)) != 0)
    {
        for (size_t i = 0; i < sizeof(expected); ++i)
        {
            if (actual[i] != expected[i])
            {
                std::fprintf(stderr, "Stage3DDraw D24S8 byte %lu: expected %u actual %u\n",
                    static_cast<unsigned long>(i), static_cast<unsigned int>(expected[i]),
                    static_cast<unsigned int>(actual[i]));
            }
        }
        return false;
    }
    return true;
}


/* EN: Five asynchronous context events execute between explicit collections.
 * RU: Пять отложенных событий контекста выполняются между явными GC. */
bool run(FVM_Runtime *runtime, const Bytes &film, FVM_AVM2ApiProfile profile,
    FVM_ExecutionMode mode, bool allowed, const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    Trace output;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result result = ok ? first_frame(film, output, context) : FVM_ERROR;
    if (allowed)
    {
        ok = ok && result == FVM_OK && output.lines.size() == 1 &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 2 && pixel(context, 255, 0, 0, 1) &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 3 && pixel(context, 0, 255, 255, 2) &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 4 && pixel(context, 0, 255, 0, 3) && depth(context, 91, 91) &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 5 && pixel(context, 0, 255, 0, 4) && depth(context, 0xa7, 0x75) &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines == expected && pixel(context, 128, 128, 128, 5, 191) &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
                stats.interpreter_entries && !stats.native_entries);
    }
    else
    {
        ok = ok && result == FVM_UNSUPPORTED && output.lines.empty() &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            !stats.native_entries && !stats.interpreter_entries;
    }
    std::printf("Stage3DDraw SWF %u profile %d engine %d: %s native=%lu\n",
        static_cast<unsigned int>(film[3]), profile, mode, ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0));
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


/* EN: Shared ASC test protocol; gate SWF12/13 and seven API profiles.
 * RU: Общий протокол ASC; допуск SWF12/13 и семи профилей. */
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
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || film[0] != 'F' || film[3] != 13 || expected.size() != 6 ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        std::fprintf(stderr, "Stage3DDraw: invalid SWF or oracle (expected six trace lines, got %lu), or runtime init failed\n",
            static_cast<unsigned long>(expected.size()));
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1, FVM_AVM2_API_FP10_2,
        FVM_AVM2_API_FP10_3, FVM_AVM2_API_FP11_0};
    bool ok = true;
    for (unsigned char version = 12; version <= 13; ++version)
    {
        film[3] = version;
        for (size_t i = 0; i < sizeof(profiles) / sizeof(*profiles); ++i)
        {
            const bool allowed = version == 13 &&
                (profiles[i] == FVM_AVM2_API_AUTO || profiles[i] == FVM_AVM2_API_FP11_0);
            ok = run(runtime, film, profiles[i], FVM_EXECUTION_INTERPRETER, allowed, expected) && ok;
            if (fvm_jit_available())
            {
                ok = run(runtime, film, profiles[i], FVM_EXECUTION_JIT, allowed, expected) && ok;
            }
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

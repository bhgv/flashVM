/* Copyright (c) 2026 bhgv
 * EN: Execute source-built SWF13 Stage3D, inspect actual RGBA8 and lifecycle
 * through the owner C API, and require native JIT entries with zero fallback.
 * RU: Исполнить собранный из исходников SWF13 Stage3D, проверить RGBA8
 * и жизненный цикл через C API владельца; требовать JIT без fallback.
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


/* EN: Read an owned SWF image from path.
 * RU: Прочитать собственный образ SWF из path. */
Bytes read_file(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    return Bytes(start, std::istreambuf_iterator<char>());
}


/* EN: Validate a presented 4x3 surface including every pixel and present serial.
 * RU: Проверить показанную поверхность 4x3, каждый пиксель и номер показа. */
bool pixel(FVM_Context *context, unsigned char red, unsigned char green, unsigned char blue,
           unsigned long serial)
{
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    unsigned char rgba[48] = {0};
    if (fvm_stage3d_info(context, 0, &info) != FVM_OK || info.width != 4 ||
        info.height != 3 || info.present_id != serial || info.used_bytes != 96 ||
        fvm_stage3d_readback(context, 0, rgba, sizeof(rgba)) != FVM_OK)
    {
        return false;
    }
    unsigned char short_buffer = 61;
    if (fvm_stage3d_readback(context, 0, &short_buffer, 1) != FVM_INVALID_ARGUMENT || short_buffer != 61)
    {
        return false;
    }
    for (size_t i = 0; i < sizeof(rgba); i += 4)
    {
        if (rgba[i] != red || rgba[i + 1] != green || rgba[i + 2] != blue || rgba[i + 3] != 255)
        {
            return false;
        }
    }
    return true;
}


/* EN: No live device must leave the caller's info and pixel buffers unchanged.
 * RU: Без живого устройства info и пиксели вызывающего должны сохраняться. */
bool absent(FVM_Context *context)
{
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    info.width = 77;
    unsigned char rgba = 19;
    return fvm_stage3d_info(context, 0, &info) == FVM_NOT_FOUND && info.width == 77 &&
        fvm_stage3d_readback(context, 0, &rgba, 1) == FVM_NOT_FOUND && rgba == 19 &&
        fvm_stage3d_info(context, 1, &info) == FVM_INVALID_ARGUMENT;
}


/* EN: Execute one owner presentation and collect retained objects afterward.
 * RU: Выполнить один вывод владельца и собрать удерживаемые объекты после. */
bool render(FVM_Context *context, const Trace &output, size_t lines)
{
    return fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        output.lines.size() == lines;
}


/* EN: Exercise load gates or full lifecycle in a fresh context. All inputs are
 * borrowed; context is destroyed on every exit.
 * RU: Проверить допуск загрузки либо жизненный цикл в новом контексте.
 * Входы заимствованы; контекст удаляется при любом выходе. */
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
    FVM_Result result = ok ? first_frame(film, output, context) : FVM_ERROR;
    if (allowed)
    {
        ok = ok && result == FVM_OK && output.lines.size() == 3 && absent(context) &&
            render(context, output, 5) && pixel(context, 255, 0, 0, 1) &&
            render(context, output, 7) && pixel(context, 0, 255, 0, 2) &&
            render(context, output, 9) && absent(context) &&
            render(context, output, 11) && pixel(context, 0, 0, 255, 1) &&
            render(context, output, 13) && absent(context) &&
            render(context, output, 13) && output.lines == expected &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
                stats.interpreter_entries && !stats.native_entries);
        if (ok)
        {
            /* EN: Reload a live context before disposal; no old plane is visible.
             * RU: Заменить фильм с живым контекстом до dispose; старой плоскости нет. */
            output.lines.clear();
            ok = first_frame(film, output, context) == FVM_OK &&
                render(context, output, 5) && pixel(context, 255, 0, 0, 1) &&
                fvm_load_memory(context, &film[0], film.size()) == FVM_OK && absent(context);
        }
    }
    else
    {
        ok = ok && result == FVM_UNSUPPORTED && output.lines.empty() &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            !stats.native_entries && !stats.interpreter_entries;
    }
    std::printf("Stage3D SWF %u profile %d engine %d: %s native=%lu\n",
        static_cast<unsigned int>(film[3]), profile, mode, ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0));
    if (!ok)
    {
        std::fprintf(stderr, "result=%d, allowed=%d, lines=%lu\n", result, allowed,
            static_cast<unsigned long>(output.lines.size()));
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Standard ASC runner; compile both optimization modes outside Git.
 * RU: Стандартный раннер ASC; собрать оба режима оптимизации вне Git. */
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
    if (film.size() < 8 || film[0] != 'F' || film[3] != 13 || expected.size() != 13 ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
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

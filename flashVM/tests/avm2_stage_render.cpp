/* Copyright (c) 2026 bhgv
 * EN: Exercise the owner-thread presentation boundary without a window or raster worker.
 * RU: Проверить границу вывода в потоке владельца без окна и потока растеризации.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/stage.h"
#include "flashvm/swf.h"
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const char *const Expected[] = {
    "exit|1", "exit|2", "requested", "render|2|true|true|false|false",
    "detached|2|true|true", "exit|3", "render|3|true|true|false|false", "exit|4"
}; /* Each presentation follows its frame scripts, with no event during the invalidate call. */

const char *const ClockExpected[] = {
    "authored|24", "minimum|0.01", "maximum|1000", "finite|1000",
    "tick|1|25", "tick|2|50", "tick|3|50"
}; /* The live rate changes from a frame listener once 40 ms of credit is due. */


/* EN: Advance an entered movie by controlled elapsed time and reload its authored clock.
 * RU: Продвинуть запущенный фильм на заданное время и восстановить исходные часы перезагрузкой. */
bool clock(FVM_Context *context, const Bytes &image, const Trace &output)
{
    double rate = 0;
    FVM_SWFInfo authored;
    authored.struct_size = sizeof(authored);
    return fvm_stage_get_frame_rate(context, &rate) == FVM_OK && rate == 25 &&
        fvm_advance(context, 20) == FVM_OK && output.lines.size() == 4 &&
        fvm_advance(context, 20) == FVM_OK && output.lines.size() == 5 &&
        fvm_stage_get_frame_rate(context, &rate) == FVM_OK && rate == 50 &&
        fvm_advance(context, 10) == FVM_OK && output.lines.size() == 5 &&
        fvm_advance(context, 30) == FVM_OK && output.lines.size() == 7 &&
        fvm_swf_info(context, &authored) == FVM_OK && authored.frame_rate_fixed8 == 24U * 256U &&
        fvm_load_memory(context, &image[0], image.size()) == FVM_OK &&
        fvm_stage_get_frame_rate(context, &rate) == FVM_OK && rate == 24;
}


/* EN: Advance four frames and present only at the explicit owner boundary.
 * RU: Выполнить четыре кадра и доставить событие только на явной границе владельца. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, bool timed)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = first_frame(image, output, context);
    }
    if (timed && result == FVM_OK && !clock(context, image, output))
    {
        result = FVM_ERROR;
    }
    for (unsigned int tick = 1; !timed && result == FVM_OK && tick <= 4; ++tick)
    {
        if (tick != 1)
        {
            result = fvm_movieclip_advance(context, output.root, 1);
        }
        int redraw = 0;
        if (result == FVM_OK)
        {
            result = fvm_stage_take_update(context, &redraw);
        }
        if (result == FVM_OK && (tick == 2 || tick == 3) && !redraw)
        {
            result = FVM_ERROR;
        }
        if (result == FVM_OK)
        {
            result = fvm_gc_collect(context, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_stage_prepare_render(context);
        }
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const std::vector<std::string> expected = timed ?
        std::vector<std::string>(ClockExpected, ClockExpected + sizeof(ClockExpected) / sizeof(*ClockExpected)) :
        std::vector<std::string>(Expected, Expected + sizeof(Expected) / sizeof(*Expected));
    const bool passed = result == FVM_OK && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (!passed)
    {
        std::fprintf(stderr, "Stage render mode %d returned %d\n", mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Read the compiled SWF and run the same owner sequence in both VM engines.
 * RU: Прочитать собранный SWF и выполнить одну последовательность в обоих движках. */
int main(int argc, char **argv)
{
    const bool timed = argc == 3 && !std::strcmp(argv[1], "--clock");
    if (argc != 2 && !timed)
    {
        return 77;
    }
    std::ifstream source(argv[timed ? 2 : 1], std::ios::binary);
    const std::istreambuf_iterator<char> start(source);
    const Bytes image(start, (std::istreambuf_iterator<char>()));
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image, timed);
    const bool compiled = verify(runtime, FVM_EXECUTION_JIT, image, timed);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}

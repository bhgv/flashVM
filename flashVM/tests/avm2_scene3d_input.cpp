/* Copyright (c) 2026 bhgv
 * EN: Drive AS3 spatial input through real host pointer events in both engines.
 * RU: Проверить пространственный ввод AS3 реальными событиями хоста в обоих движках.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/mouse.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{


/* EN: One complete primary-button click with the current Stage pixels.
 * RU: Полный щелчок основной кнопки в текущих пикселях сцены. */
bool click(FVM_Context *context, int x, int y)
{
    return fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, x, y) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, x, y) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, x, y) == FVM_OK;
}


/* [GC:] EN: Exercise a display tree before and after viewport, mask and
 * visibility changes made by AS3 event handlers. Verify actual JIT entries.
 * RU: Проверить дерево до и после изменения viewport, маски и видимости
 * обработчиками AS3. Проверить реальные нативные входы JIT. */
bool exercise(FVM_Runtime *runtime, FVM_ExecutionMode mode, const avm2_test::Bytes &image,
               const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    avm2_test::Trace output;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        avm2_test::first_frame(image, output, context) == FVM_OK &&
        fvm_gc_collect(context, 0) == FVM_OK;
    const bool delivered = ready && click(context, 100, 100) && click(context, 100, 100) &&
        click(context, 85, 85) && click(context, 85, 85) &&
        click(context, 90, 90) && click(context, 105, 105) && fvm_gc_collect(context, 0) == FVM_OK;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool success = delivered && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (!success)
    {
        std::fprintf(stderr, "spatial input mode %d: delivered=%d, %lu lines expected %lu\n",
            mode, delivered ? 1 : 0, static_cast<unsigned long>(output.lines.size()),
            static_cast<unsigned long>(expected.size()));
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "actual: %s\n", output.lines[i].c_str());
        }
    }
    else
    {
        std::printf("AVM2 input mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    fvm_context_destroy(context);
    return success;
}
}


/* EN: Accept the same reference command as the independent ASC runner.
 * RU: Принять ту же команду reference, что и независимый ASC runner. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77; /* The independent ASC fixture has not been built. */
    }
    if (argc != 5 || std::strcmp(argv[1], "--reference") || std::strcmp(argv[4], "1"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    std::ifstream trace(argv[3]);
    const avm2_test::Bytes image((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(trace, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (image.empty() || expected.empty() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = exercise(runtime, FVM_EXECUTION_INTERPRETER, image, expected);
    const bool compiled = exercise(runtime, FVM_EXECUTION_JIT, image, expected);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}

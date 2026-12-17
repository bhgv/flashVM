/* Copyright (c) 2026 bhgv
 * EN: Drive AS3 Sprite drag closures with native pointer motion and a mouse event.
 * RU: Проверить функции перетаскивания Sprite движением указателя и событием мыши.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/mouse.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{


/* EN: Advance the pointer beyond the Sprite's bounds, then release the drag through AS3.
 * RU: Вывести указатель за границы Sprite и завершить перетаскивание через AS3. */
bool exercise(FVM_Context *context, FVM_ExecutionMode mode, const avm2_test::Bytes &image)
{
    avm2_test::Trace output;
    FVM_Value active, stopped;
    FVM_Affine position;
    return !image.empty() && fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        avm2_test::first_frame(image, output, context) == FVM_OK &&
        output.lines.size() == 1 && output.lines[0] == "methods 2 0 true" &&
        fvm_exec_drag_target(context, &active) == FVM_OK && active.type == FVM_VALUE_OBJECT &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 100, 100) == FVM_OK &&
        fvm_movieclip_get_matrix(context, active.object, &position) == FVM_OK &&
        position.x0 == 30 && position.y0 == 40 &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 32, 42) == FVM_OK &&
        fvm_exec_drag_target(context, &stopped) == FVM_OK && stopped.type == FVM_VALUE_UNDEFINED &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 15, 25) == FVM_OK &&
        fvm_movieclip_get_matrix(context, active.object, &position) == FVM_OK &&
        position.x0 == 30 && position.y0 == 40 && output.lines.size() == 4 &&
        output.lines[1] == "over true" && output.lines[2] == "stopped 30 40 true" &&
        output.lines[3] == "last drop true";
}
}


/* EN: Accept source-built SWF 9 movies and exercise each in both execution modes.
 * RU: Принять собранные из исходника SWF 9 и проверить их в обоих режимах выполнения. */
int main(int argc, char **argv)
{
    if (argc < 2)
    {
        return 77;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (int i = 1; i < argc; ++i)
    {
        std::ifstream input(argv[i], std::ios::binary);
        const avm2_test::Bytes image((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        for (size_t j = 0; j < sizeof(modes) / sizeof(*modes); ++j)
        {
            FVM_Context *context = 0;
            const bool ok = fvm_context_create(runtime, &context) == FVM_OK && exercise(context, modes[j], image);
            std::printf("AVM2 Sprite drag in mode %d, %s: %s\n", modes[j], argv[i], ok ? "PASS" : "FAIL");
            fvm_context_destroy(context);
            passed = passed && ok;
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

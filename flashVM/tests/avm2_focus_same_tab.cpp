/* Copyright (c) 2026 bhgv
 * EN: Compare SWF 9 Tab focus on the sole candidate in the interpreter and JIT.
 * RU: Сравнить Tab для единственной цели фокуса SWF 9 в интерпретаторе и JIT.
 */
#include "avm2_fixture.hpp"
#include "flashvm/clip_actions.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/keyboard.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const char *const Expected[] = {
    "stage 2 true true false none",
    "focusIn candidate none candidate",
    "target 2 true true 9 false true",
    "stage 3 false true true candidate",
    "target 2 true true 9 true true",
    "focusOut candidate alternate alternate",
    "focusIn alternate candidate alternate",
    "stage 3 false true false alternate"
}; /* Initial selection, cancelled same-target Tab, and nested focus redirection. */


/* EN: Send a complete Tab gesture to the live root, with Shift held when reverse is true.
 * RU: Доставить Tab корню фильма, удерживая Shift при reverse=true. */
FVM_Result tab(FVM_Context *context, FVM_Object *root, bool reverse)
{
    FVM_KeyboardState state = {};
    state.struct_size = sizeof(state);
    state.last_code = FVM_KEY_TAB;
    state.down[FVM_KEY_TAB] = 1;
    state.down[FVM_KEY_SHIFT] = reverse;
    FVM_Result result = fvm_input_dispatch_keyboard(context, &state, 1);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_dispatch_key_press(context, root, FVM_CLIP_KEY_TAB);
    }
    state.down[FVM_KEY_TAB] = 0;
    return result == FVM_OK ? fvm_input_dispatch_keyboard(context, &state, 0) : result;
}


/* EN: Load the file into a fresh context and compare its full event order.
 * RU: Загрузить файл в новый контекст и сравнить полный порядок событий. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const char *path)
{
    std::ifstream input(path, std::ios::binary);
    typedef std::istreambuf_iterator<char> Iterator;
    const Bytes swf((Iterator(input)), Iterator());
    FVM_Context *context = 0;
    if (swf.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        std::fprintf(stderr, "Cannot start %s\n", path);
        return false;
    }
    Trace output;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = first_frame(swf, output, context);
    }
    for (unsigned int press = 0; result == FVM_OK && press < 3; ++press)
    {
        result = tab(context, output.root, press == 2);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool valid = result == FVM_OK && output.lines ==
        std::vector<std::string>(Expected, Expected + sizeof(Expected) / sizeof(*Expected)) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.fallbacks : !stats.native_entries && stats.interpreter_entries);
    if (!valid)
    {
        std::fprintf(stderr, "%s mode %d returned %d\n", path, mode, result);
        for (size_t line = 0; line < output.lines.size(); ++line)
        {
            std::fprintf(stderr, "%s\n", output.lines[line].c_str());
        }
    }
    fvm_context_destroy(context);
    return valid;
}
}


/* EN: Verify the two optimization variants supplied as argv[1] and argv[2].
 * RU: Проверить варианты с оптимизацией и без, переданные в argv[1] и argv[2]. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (argc != 3 || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    bool valid = true;
    for (int file = 1; file < argc; ++file)
    {
        valid = verify(runtime, FVM_EXECUTION_INTERPRETER, argv[file]) && valid;
        valid = verify(runtime, FVM_EXECUTION_JIT, argv[file]) && valid;
    }
    fvm_runtime_destroy(runtime);
    return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}

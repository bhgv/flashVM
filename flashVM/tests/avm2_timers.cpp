/* Copyright (c) 2026 bhgv
 * EN: Run source-built Timer movies through the real owner poll in both engines.
 * RU: Запустить фильмы Timer из исходников через настоящий опрос в обоих режимах.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/stage.h"
#include "flashvm/timers.h"
#include "../ports/thread_port.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const char *const Expected[] = {
    "authored|true|[TimerEvent type=\"custom\" bubbles=true cancelable=true eventPhase=2]",
    "clock|true", "delay|2066", "dispatch|true|false|0|2|60000", "tick|1|true|2",
    "clone|true|[TimerEvent type=\"timer\" bubbles=false cancelable=false eventPhase=2]", "timeout|data|42",
    "interval|7", "tick|2|true|2", "complete|2|false|timerComplete", "reset|0"
}; /* Visible delivery order, including callbacks which change the live queue. */


/* EN: Poll one due batch after waiting beyond a millisecond registration.
 * RU: Опросить одну порцию после гарантированного срока миллисекундных вызовов. */
bool poll(FVM_Context *context, unsigned int expected)
{
    fvm_port_thread_sleep_us(25000);
    unsigned int delivered = 0;
    const FVM_Result result = fvm_timers_poll(context, &delivered);
    if (result != FVM_OK || delivered != expected)
    {
        std::fprintf(stderr, "Timer poll returned %d and delivered %u (wanted %u)\n", result, delivered, expected);
        return false;
    }
    return true;
}


/* EN: Verify one run with traced strings, collection, real native entries and clock hints.
 * RU: Проверить один запуск со сборкой строк и объектов, машинными входами и подсказками часов. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    const FVM_Result started = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK ? first_frame(image, output, context) : FVM_ERROR;
    int redraw = 0, pending = 0;
    unsigned long wait = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = started == FVM_OK && output.lines.size() == 4 &&
        fvm_timers_next_delay(context, 100, &wait, &pending) == FVM_OK && pending && wait <= 1 &&
        fvm_gc_collect(context, 0) == FVM_OK && poll(context, 3) &&
        fvm_stage_take_update(context, &redraw) == FVM_OK && redraw && poll(context, 1) &&
        fvm_timers_next_delay(context, 100, &wait, &pending) == FVM_OK && !pending && wait == 100 &&
        output.lines == std::vector<std::string>(Expected, Expected + sizeof(Expected) / sizeof(*Expected)) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (passed)
    {
        std::printf("AVM2 timers mode %d on %s, %lu native entries\n", mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 timers mode %d failed, startup status %d\n", mode, started);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Feed each optimized or unoptimized SWF to both engine modes.
 * RU: Подать каждую оптимизированную или обычную сборку SWF в оба режима. */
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
    bool passed = true;
    for (int i = 1; i < argc; ++i)
    {
        std::ifstream input(argv[i], std::ios::binary);
        const Bytes bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        passed = verify(runtime, FVM_EXECUTION_INTERPRETER, bytes) && passed;
        passed = verify(runtime, FVM_EXECUTION_JIT, bytes) && passed;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

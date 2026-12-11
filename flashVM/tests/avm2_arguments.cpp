/* Copyright (c) 2026 bhgv
 * EN: Check arguments capture, callee identity and validation in both AVM2 engines.
 * RU: Проверить захват arguments, идентичность callee и верификацию в обоих движках AVM2.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Assemble a closure returning arguments and a method calling it with two actuals.
 * flags selects the ABC signature, and registers controls the callee frame size.
 * RU: Собрать замыкание, возвращающее arguments, и вызвать его с двумя аргументами.
 * flags выбирает сигнатуру ABC, а registers определяет размер кадра. */
Bytes closure_movie(unsigned char flags, unsigned char registers)
{
    const unsigned char prefix[] = {
        16, 0, 46, 0, 0, 0, 0,
        5, 5, 't', 'r', 'a', 'c', 'e', 6, 'l', 'e', 'n', 'g', 't', 'h', 1, '1', 6, 'c', 'a', 'l', 'l', 'e', 'e',
        2, 0x16, 0, 0,
        5, 7, 1, 1, 7, 1, 2, 7, 1, 3, 7, 1, 4,
        2, 0, 0, 0, 0, 1, 0, 0, 0, flags,
        0, 0, 1, 0, 0, 2
    };
    Bytes abc(prefix, prefix + sizeof(prefix));
    const unsigned char entry[] = {
        0xd0, 0x30, 0x40, 1, 0xd5,
        0xd1, 0x20, 0x24, 4, 0x24, 9, 0x41, 2, 0xd6,
        0x5d, 1, 0xd2, 0x66, 2, 0xd2, 0x66, 3, 0xd2, 0x66, 4, 0xd1, 0xac, 0xd1, 0x95, 0x4f, 1, 4, 0x47
    };
    const unsigned char valid[] = {0xd2, 0x48};
    const unsigned char missing[] = {0x21, 0x48};
    body(abc, 0, 5, 3, 0, 1, entry, sizeof(entry));
    body(abc, 1, 1, registers, 1, 1, registers == 3 ? valid : missing, sizeof(valid));
    return movie(abc, 0);
}


/* EN: Verify invalid ABC is rejected before playback on a fresh context.
 * RU: Проверить отказ в загрузке некорректного ABC до исполнения. */
bool rejects_invalid(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    const Bytes both = closure_movie(5, 3);
    const Bytes missing = closure_movie(1, 2);
    const bool passed = fvm_load_memory(context, &both[0], both.size()) == FVM_INVALID_ARGUMENT &&
        fvm_load_memory(context, &missing[0], missing.size()) == FVM_INVALID_ARGUMENT;
    fvm_context_destroy(context);
    return passed;
}


/* EN: Compare image output in mode and confirm that the selected engine really ran.
 * RU: Сверить вывод image в mode и подтвердить запуск выбранного движка. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    Trace output;
    const FVM_Result result = ready ? first_frame(image, output, context) : FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
            !stats.native_entries && stats.interpreter_entries) &&
        fvm_gc_collect(context, 0) == FVM_OK;
    if (passed)
    {
        std::printf("AVM2 arguments mode %d on %s, %lu native entries\n",
                    mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 arguments mode %d returned %d\n", mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "  %s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}


/* EN: Read a temporary SWF compiled by Flex from file.
 * RU: Прочитать временный SWF, собранный Flex и сохранённый в file. */
Bytes read_movie(const char *file)
{
    std::ifstream input(file, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}
}


/* EN: Run the in-memory ABC and any external Flex SWF path from argv.
 * RU: Запустить ABC из памяти и каждый внешний SWF от Flex из argv. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const char *const flex[] = {
        "constructor 0 true function", "actual 1 4 2 4 true extra 2 true",
        "actual 2 8 0 undefined false undefined 0 true", "actual 3 7 3 7 true false 3 true",
        "recurse 6", "static 9/1/true 12/2/true", "closures 27 41",
        "types -1 true false true number object undefined", "globals true true number", "scalar 4294967295 2.5 0 false null true"
    };
    const std::vector<std::string> expected(flex, flex + sizeof(flex) / sizeof(*flex));
    const std::vector<std::string> closure(1, "2 9 true function");
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = rejects_invalid(runtime);
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes) && passed; ++i)
    {
        passed = run(runtime, modes[i], closure_movie(1, 3), closure);
        for (int file = 1; file < argc && passed; ++file)
        {
            passed = run(runtime, modes[i], read_movie(argv[file]), expected);
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

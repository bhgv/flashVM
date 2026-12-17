/* Copyright (c) 2026 bhgv
 * EN: Execute host-built SWF 9 scripts and compare their trace in both engines.
 * RU: Выполнить собранные хостом SWF 9 и сверить трассу в обоих режимах.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/exception.h"
#include "flashvm/jit.h"
#include "flashvm/stage.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Check the borrowed image and expected lines in a fresh execution context.
 * RU: Проверить заимствованные image и ожидаемые строки в новом контексте. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
            const std::vector<std::string> &expected, const char *thrown_text)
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
    if (result == FVM_OK)
    {
        result = fvm_stage_prepare_render(context);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    FVM_Value thrown;
    const bool expected_result = thrown_text ?
        result == FVM_EXCEPTION && fvm_exception_get(context, &thrown) == FVM_OK &&
            thrown.type == FVM_VALUE_STRING && fvm_value_string_size(&thrown) == std::strlen(thrown_text) &&
            std::memcmp(thrown.string, thrown_text, std::strlen(thrown_text)) == 0 :
        result == FVM_OK;
    const bool passed = expected_result && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (passed)
    {
        std::printf("Compiled SWF 9 mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "Compiled SWF 9 mode %d returned %d\n", mode, result);
        FVM_ExceptionInfo exception;
        FVM_Value thrown;
        if (result == FVM_EXCEPTION && fvm_exception_info(context, &exception) == FVM_OK)
        {
            std::fprintf(stderr, "%s:%lu %s\n", exception.source, exception.line, exception.message);
        }
        else if (result == FVM_EXCEPTION && fvm_exception_get(context, &thrown) == FVM_OK &&
            thrown.type == FVM_VALUE_STRING)
        {
            std::fprintf(stderr, "%s\n", thrown.string);
        }
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Check ordered (trace, movie) pairs with an optional uncaught string value.
 * RU: Проверить пары (трасса, фильм) с необязательной неперехваченной строкой. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    const bool throwing = argc > 2 && std::strcmp(argv[1], "--throws") == 0;
    const int first = throwing ? 3 : 1;
    if (argc <= first || (argc - first) % 2)
    {
        return EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = true;
    for (int i = first; i < argc && passed; i += 2)
    {
        std::ifstream text(argv[i]);
        std::ifstream source(argv[i + 1], std::ios::binary);
        std::vector<std::string> expected;
        std::string line;
        while (std::getline(text, line))
        {
            expected.push_back(line);
        }
        const Bytes image((std::istreambuf_iterator<char>(source)), std::istreambuf_iterator<char>());
        const char *exception = throwing ? argv[2] : 0;
        passed = text.eof() && verify(runtime, FVM_EXECUTION_INTERPRETER, image, expected, exception) &&
            verify(runtime, FVM_EXECUTION_JIT, image, expected, exception);
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* Copyright (c) 2026 bhgv
 * EN: Verify AVM2 string and numeric members from raw ABC and Flex SWF 9.
 * RU: Проверить строковые и числовые методы AVM2 на ABC и SWF 9 из Flex.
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


/* EN: Create one trace with counted UTF-16 access, Math and numeric bounds.
 * RU: Собрать trace с доступом к UTF-16, Math и числовым пределам. */
Bytes core_movie()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "length", "charCodeAt", "Math", "max", "int", "MAX_VALUE"};
    const size_t count = sizeof(names) / sizeof(*names);
    u30(abc, static_cast<unsigned long>(count + 2));
    for (size_t i = 0; i < count; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char text[] = {6, 'A', 0, 0xf0, 0x9f, 0x99, 0x82};
    abc.insert(abc.end(), text, text + sizeof(text));
    const unsigned char spaces[] = {2, 0x16, 0, 0};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, static_cast<unsigned long>(count + 1));
    for (size_t i = 1; i <= count; ++i)
    {
        abc.push_back(7); /* QName in the public namespace. */
        abc.push_back(1);
        u30(abc, static_cast<unsigned long>(i));
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30, 0x5d, 1,                   /* trace receiver. */
        0x2c, 8, 0x66, 2,                     /* text.length. */
        0x2c, 8, 0x24, 2, 0x46, 3, 1,         /* text.charCodeAt(2). */
        0x60, 4, 0x24, 1, 0x24, 4, 0x24, 9, 0x46, 5, 3, /* Math.max(1, 4, 9). */
        0x60, 6, 0x66, 7,                     /* int.MAX_VALUE. */
        0x4f, 1, 4, 0x47
    };
    body(abc, 0, 7, 1, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}


/* EN: Require exact trace and native or interpreter entry in the chosen mode.
 * RU: Сверить trace и вход в машинный код либо интерпретатор в выбранном режиме. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
    const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace trace;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result result = ready ? first_frame(image, trace, context) : FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK && trace.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
            !stats.native_entries && stats.interpreter_entries) &&
        fvm_gc_collect(context, 0) == FVM_OK;
    if (passed)
    {
        std::printf("AVM2 text and numeric mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 text and numeric mode %d failed with %d\n", mode, result);
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Test the raw movie and any source-built SWF files passed by the caller.
 * RU: Проверить ABC в памяти и переданные фильмы, собранные из исходников. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const char *const lines[] = {
        "units 5 0 55357 2 true", "ranges Z bc 5 bc a", "search 1 1 0 -1",
        "split 3 a|b| a:b 5 0", "case яa ЯA xnull4undefined", "scalar 4 4",
        "constants true -2147483648 4294967295 true true", "math 9 -4 32 9 -Infinity true -Infinity",
        "coercion 7 2 xtext 12", "functions 2 Z 10", "random true"
    };
    const std::vector<std::string> expected(lines, lines + sizeof(lines) / sizeof(*lines));
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes) && passed; ++i)
    {
        passed = verify(runtime, modes[i], core_movie(), std::vector<std::string>(1, "4 55357 9 2147483647"));
        for (int file = 1; file < argc && passed; ++file)
        {
            std::ifstream input(argv[file], std::ios::binary);
            const std::istreambuf_iterator<char> start(input);
            const Bytes image(start, (std::istreambuf_iterator<char>()));
            passed = verify(runtime, modes[i], image, expected);
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* Copyright (c) 2026 bhgv
 * EN: Verify property opcodes and optional Flex SWF 9 playback in both dispatch modes.
 * RU: Проверить команды свойств и дополнительные SWF 9 Flex в обоих режимах.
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

Bytes dynamic_literal(unsigned int depth)
{
    const unsigned char pool[] = {
        16, 0, 46, 0, 0, 0, 0, /* Version and numeric pools. */
        3, 5, 't', 'r', 'a', 'c', 'e', 1, 'n',
        2, 0x16, 0, 2, 1, 1, /* Public namespace and the singleton namespace set. */
        4, 7, 1, 1, 7, 1, 2, 0x1b, 1, /* trace, n, public MultinameL. */
        1, 0, 0, 0, 0, 0, 0, /* One method, no metadata or classes. */
        1, 0, 0, 1 /* One eager script with no traits and one body. */
    };
    Bytes abc(pool, pool + sizeof(pool));
    const unsigned char code[] = {
        0xd0, 0x30, 0x2c, 2, 0x24, 6, 0x55, 1, 0xd5, /* o = {n: 6}. */
        0x5d, 1, 0x2c, 2, 0xd1, 0xb4, /* trace("n" in o, ...). */
        0xd1, 0x2c, 2, 0x6a, 3, /* delete o["n"]. */
        0x2c, 2, 0xd1, 0xb4, 0x4f, 1, 3, 0x47
    };
    body(abc, 0, depth, 2, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}

Bytes read_movie(const char *file)
{
    std::ifstream input(file, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
            const char *const *expected, size_t count)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    const std::vector<std::string> lines(expected, expected + count);
    Trace trace;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result result = ready ? first_frame(image, trace, context) : FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const Bytes invalid = dynamic_literal(4);
    const bool passed = result == FVM_OK && trace.lines == lines &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
            !stats.native_entries && stats.interpreter_entries) &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_load_memory(context, &invalid[0], invalid.size()) == FVM_INVALID_ARGUMENT;
    if (!passed)
    {
        std::fprintf(stderr, "Dynamic playback mode %d returned %d\n", mode, result);
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "  %s\n", trace.lines[i].c_str());
        }
    }
    else
    {
        std::printf("Dynamic playback mode %d on %s, %lu native entries\n", mode, fvm_jit_backend_name(),
                    stats.native_entries);
    }
    fvm_context_destroy(context);
    return passed;
}
}

int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const char *literal[] = {"true true false"};
    const char *flex[] = {
        "own 9 2 text undefined 17 counted", "contains true true false", "call 7",
        "delete true true false 9 false", "accessor 13 true false", "readonly 1074",
        "sealed write 1056", "sealed read 1069 false false",
        "types true true true false true true 2030", "caught renamed: short", "clip 3 8 true false", "plain true true false"
    };
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; passed && i < sizeof(modes) / sizeof(*modes); ++i)
    {
        passed = verify(runtime, modes[i], dynamic_literal(5), literal, sizeof(literal) / sizeof(*literal));
        for (int file = 1; passed && file < argc; ++file)
        {
            passed = verify(runtime, modes[i], read_movie(argv[file]), flex, sizeof(flex) / sizeof(*flex));
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

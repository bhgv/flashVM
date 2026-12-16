/* Copyright (c) 2026 bhgv
 * EN: Exercise AVM2 RegExp through raw ABC and optimized or plain SWF 9 movies.
 * RU: Проверить RegExp AVM2 через ABC и фильмы SWF 9 с оптимизацией и без.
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


/* EN: Create one trace with a global RegExp and a literal String search.
 * RU: Собрать trace с глобальным RegExp и поиском по строковому выражению. */
Bytes regexp_movie()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "RegExp", "test", "lastIndex", "search", "b", "g", "ab"};
    const size_t count = sizeof(names) / sizeof(*names);
    u30(abc, static_cast<unsigned long>(count + 1));
    for (size_t i = 0; i < count; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {2, 0x16, 0, 0};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, 6);
    for (unsigned long i = 1; i < 6; ++i)
    {
        abc.push_back(7); /* Public QName. */
        abc.push_back(1);
        u30(abc, i);
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30, 0x60, 2, 0x2c, 6, 0x2c, 7, 0x42, 2, 0xd5, /* new RegExp("b", "g"). */
        0x5d, 1,
        0xd1, 0x2c, 8, 0x46, 3, 1,                            /* r.test("ab"). */
        0xd1, 0x66, 4,                                        /* r.lastIndex. */
        0x2c, 8, 0x2c, 6, 0x46, 5, 1,                         /* "ab".search("b"). */
        0x4f, 1, 3, 0x47
    };
    body(abc, 0, 6, 2, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}


/* EN: Check exact trace, chosen execution mode and post-execution collection.
 * RU: Сверить вывод, выбранный режим и сборку мусора после исполнения. */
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
        std::printf("AVM2 RegExp mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 RegExp mode %d failed with %d\n", mode, result);
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Run raw ABC and every source-built SWF path passed in argv.
 * RU: Выполнить ABC и каждый SWF, собранный из исходников и переданный через argv. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const char *const lines[] = {
        "capture Ab12 Ab 12 Ab 3 7 true true true", "cursor cD undefined 8 10 false 0",
        "method 1 true 10 true true false 22", "clone true 0 true true", "global Ab12|cD 0 0",
        "search 3 7 5 -1 true", "units 2 true true true true 2 1", "flags true true false false",
        "split a|,|b|-|c a|,|b a|b",
        "replace 12:ab:ab12:$ 3:cd:cd3:$ aXb b[b][][a]", "callback Ab[5:12:10] cD -a-", "syntax true"
    };
    const std::vector<std::string> expected(lines, lines + sizeof(lines) / sizeof(*lines));
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes) && passed; ++i)
    {
        passed = verify(runtime, modes[i], regexp_movie(), std::vector<std::string>(1, "true 2 1"));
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

/* Copyright (c) 2026 bhgv
 * EN: Check AVM2 Array methods in raw ABC and in SWF 9 movies assembled by Flex.
 * RU: Проверить методы Array AVM2 на ABC и фильмах SWF 9, собранных Flex.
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


/* EN: Assemble a raw Array smoke test, or a sparse search that exceeds the budget.
 * RU: Собрать базовую проверку Array либо поиск по пропускам с исчерпанием бюджета. */
Bytes array_movie(bool exhaust_budget = false)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "indexOf", "lastIndexOf", "map", "length", "7", "Array", "sort", "NUMERIC"};
    const size_t count = sizeof(names) / sizeof(*names);
    u30(abc, static_cast<unsigned long>(count + 1));
    for (size_t i = 0; i < count; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {2, 0x16, 0, 0};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, static_cast<unsigned long>(count + 1));
    for (size_t i = 1; i <= count; ++i)
    {
        abc.push_back(7); /* Public QName. */
        abc.push_back(1);
        u30(abc, static_cast<unsigned long>(i));
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30,
        0x24, 7, 0x2c, 6, 0x24, 7, 0x21, 0x56, 4, 0xd5, /* a = [7, "7", 7, undefined] */
        0x5d, 1,
        0xd1, 0x24, 7, 0x46, 2, 1, /* a.indexOf(7) */
        0xd1, 0x24, 7, 0x46, 3, 1, /* a.lastIndexOf(7) */
        0xd1, 0x21, 0x46, 2, 1,    /* a.indexOf(undefined) */
        0xd1, 0x20, 0x46, 4, 1, 0x66, 5, /* a.map(null).length */
        0x4f, 1, 4,
        0x5d, 1, 0x24, 10, 0x24, 2, 0x56, 2,               /* [10, 2] */
        0x60, 7, 0x66, 9, 0x46, 8, 1, 0x4f, 1, 1, 0x47     /* trace(a.sort(Array.NUMERIC)) */
    };
    const unsigned char sparse[] = {
        0xd0, 0x30, 0x60, 7, 0x25, 0xff, 0xff, 0x01, 0x42, 1, /* new Array(32767) */
        0x24, 7, 0x46, 2, 1, 0x29, 0x47                         /* Search every hole. */
    };
    body(abc, 0, 6, 2, 0, 1, exhaust_budget ? sparse : code,
         exhaust_budget ? sizeof(sparse) : sizeof(code));
    return movie(abc, 0);
}


/* EN: Read and write numeric indices using a MultinameL with a nonpublic namespace.
 * RU: Прочитать и записать целые индексы через MultinameL с непубличным пространством. */
Bytes qualified_index_movie()
{
    const unsigned char header[] = {16, 0, 46, 0, 1, 1, 1, 4};
    Bytes abc(header, header + sizeof(header));
    string(abc, "trace");
    string(abc, "named");
    string(abc, "length");
    const unsigned char declarations[] = {
        3, 0x16, 0, 0x08, 2, /* Public and named namespaces. */
        2, 1, 2,             /* One set containing only the named namespace. */
        4, 0x07, 1, 1, 0x1b, 1, 0x07, 1, 3,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1
    };
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    const unsigned char code[] = {
        0xd0, 0x30, 0x24, 11, 0x56, 1, 0xd5,      /* a = [11] */
        0xd1, 0x24, 1, 0x24, 37, 0x61, 2,        /* Write a[1] through the namespace set. */
        0x5d, 1, 0xd1, 0x24, 0, 0x66, 2,         /* Read a[0]. */
        0xd1, 0x24, 1, 0x66, 2, 0xd1, 0x66, 3,   /* Read a[1] and a.length. */
        0x4f, 1, 3, 0x47
    };
    body(abc, 0, 4, 2, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}


/* EN: Run image in mode and check the status, trace and selected engine's entry.
 * RU: Выполнить image в режиме mode и сверить статус, вывод и вход в выбранный движок. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
            const std::vector<std::string> &expected, FVM_Result expected_status = FVM_OK)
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
    const bool passed = ready && result == expected_status && trace.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries) &&
        fvm_gc_collect(context, 0) == FVM_OK;
    if (passed)
    {
        std::printf("AVM2 Array mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 Array mode %d failed with %d\n", mode, result);
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Verify the raw movie and any optimized or unoptimized Flex builds passed in argv.
 * RU: Проверить ABC в памяти и переданные варианты сборки Flex. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    config.instruction_limit = 24576;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const char *const lines[] = {
        "search 0 1 2 2 0 -1 -1", "visit 0=undefined;1=5;2=6;3=undefined; 5 0 3",
        "results 5 hole,15,18,hole,33 5,11", "retained 4 null", "predicates false true 3 true 5 true false 0",
        "bound 2 hole,15,18,hole,33 2 true", "prototype 6,12 12,hole 0",
        "override own", "bound receiver true",
        "callback type true", "arity true", "caught callback",
        "flags 1 2 4 8 16 true", "sort flag readonly 16", "case sort true а,А,б,Я",
        "indices 2,1,3,0,4 12,2,-1,3,NaN", "numeric sort NaN,12,3,2,-1", "unique 0 7,7,3",
        "sparse indices 4,0,2,1,3", "sparse sort 5 1 3 true false", "comparator true 3,2,1", "sort growth 1,2,3,9",
        "sort caught order 3,2,1", "sort type true", "getters 1,2,0 1 1 1 true",
        "fields 2,1,0", "fields order 10 2 0", "sort methods 2 0 3 8 1,2,0"
    };
    const std::vector<std::string> expected(lines, lines + sizeof(lines) / sizeof(*lines));
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes) && passed; ++i)
    {
        const char *const raw[] = {"0 2 3 0", "2,10"};
        passed = verify(runtime, modes[i], array_movie(), std::vector<std::string>(raw, raw + 2)) &&
            verify(runtime, modes[i], array_movie(true), std::vector<std::string>(), FVM_ERROR) &&
            verify(runtime, modes[i], qualified_index_movie(), std::vector<std::string>(1, "11 37 2"));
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

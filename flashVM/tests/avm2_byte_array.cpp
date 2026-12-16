/* Copyright (c) 2026 bhgv
 * EN: Exercise AVM2 ByteArray through raw ABC and optimized or plain SWF 9 movies.
 * RU: Проверить ByteArray AVM2 через ABC и фильмы SWF 9 с оптимизацией и без.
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


/* EN: Assemble a minimal Flash 9 movie performing a big-endian round trip.
 * RU: Собрать минимальный фильм Flash 9 для чтения и записи big-endian. */
Bytes byte_array_movie()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "ByteArray", "writeShort", "readUnsignedShort", "position", "flash.utils"};
    const size_t count = sizeof(names) / sizeof(*names);
    u30(abc, static_cast<unsigned long>(count + 1));
    for (size_t i = 0; i < count; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, 6, 0};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, 6);
    for (unsigned long i = 1; i < 6; ++i)
    {
        abc.push_back(7); /* QName, packaged only for ByteArray. */
        abc.push_back(i == 2 ? 2 : 1);
        u30(abc, i);
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30, 0x60, 2, 0x42, 0, 0xd5,      /* var bytes = new ByteArray(); */
        0xd1, 0x24, 0xff, 0x4f, 3, 1,           /* bytes.writeShort(-1); */
        0xd1, 0x24, 0, 0x61, 5,                 /* bytes.position = 0; */
        0x5d, 1, 0xd1, 0x46, 4, 0, 0x4f, 1, 1, /* trace(bytes.readUnsignedShort()); */
        0x47
    };
    body(abc, 0, 3, 2, 0, 1, code, sizeof(code));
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
        std::printf("AVM2 ByteArray mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 ByteArray mode %d failed with %d\n", mode, result);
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
        "type true true true true true bigEndian",
        "big 128 1 true false -2 255 -32767 65534 -2147483647 4294967294 0",
        "little 4 1 16909060 1.25 true true 36",
        "range 4 3 5 8 0 255 4 0 255 0 true true false",
        "overlap 3 4 5 255 0 255 255 0",
        "sparse 6 11 0 0", "utf 6 true a 90 0", "bom true 3 3", "text true 6", "utf-invalid 65533 255",
        "multibyte true true true 0",
        "known 0 hello", "compressed true true 120", "expanded 0 20000 0", "tail 4999 0",
        "eof 2030 0 true", "zlib-error 2058 0 65", "range-error 1506 0 1",
        "endian-error 2008 bigEndian", "readonly 1074", "constant 1074 bigEndian", "cast 1034", "utf-eof 2030 2"
    };
    const std::vector<std::string> expected(lines, lines + sizeof(lines) / sizeof(*lines));
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes) && passed; ++i)
    {
        passed = verify(runtime, modes[i], byte_array_movie(), std::vector<std::string>(1, "65535"));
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

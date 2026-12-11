/* Copyright (c) 2026 bhgv
 * EN: Validate SWF 9 object conversion and operator dispatch in both engines.
 * RU: Проверить преобразования объектов и операции SWF 9 в обоих движках.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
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


/* EN: Construct a frame whose sole operation on input is convert_o.
 * RU: Собрать кадр с единственной операцией convert_o над input. */
Bytes conversion_movie(unsigned char input)
{
    const unsigned char prefix[] = {
        16, 0, 46, 0, 0, 0, 0,
        2, 5, 't', 'r', 'a', 'c', 'e',
        2, 0x16, 0, 0, 2, 7, 1, 1,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1
    };
    Bytes abc(prefix, prefix + sizeof(prefix));
    const unsigned char code[] = {0xd0, 0x30, 0x5d, 1, input, 0x77, 0x4f, 1, 1, 0x47};
    body(abc, 0, 2, 1, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}


/* EN: Read the actual AS3 exception ID after a throwing conversion.
 * RU: Прочитать фактический код исключения AS3 после преобразования. */
bool raised(FVM_Context *context, int error)
{
    FVM_Value fault, id;
    return fvm_exception_get(context, &fault) == FVM_OK && fault.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, fault.object, "errorID", &id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && id.number == error && fvm_exception_clear(context) == FVM_OK;
}


/* EN: Run image in mode and require its trace or error plus actual native entry.
 * RU: Запустить image в режиме mode и проверить вывод либо исключение и вход в JIT. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, const std::vector<std::string> &expected,
         int error = 0)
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
    const bool passed = (error ? result == FVM_EXCEPTION && raised(context, error) : result == FVM_OK) &&
        output.lines == expected && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
            !stats.native_entries && stats.interpreter_entries) &&
        fvm_gc_collect(context, 0) == FVM_OK;
    if (passed)
    {
        std::printf("AVM2 primitive mode %d on %s, %lu native entries\n",
                    mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 primitive mode %d returned %d (expected error ID %d)\n", mode, result, error);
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


/* EN: Execute raw ABC and external Flex SWF paths from argv.
 * RU: Исполнить ABC из памяти и внешние SWF от Flex из argv. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const char *const flex[] = {
        "number 13 5 true true false -4 9 4",
        "text b a true v=9 aV|bV|aV|bV|aV|bV|aV|bV|aV|bV|bS|aV",
        "fallback text! 4 true", "default [object PrimitivePlain] [object Object] 1,2 true",
        "Object 42 true true true", "coercion error 1050", "member error 1006", "nested error 17"
    };
    const std::vector<std::string> expected(flex, flex + sizeof(flex) / sizeof(*flex));
    const std::vector<std::string> empty;
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes) && passed; ++i)
    {
        passed = run(runtime, modes[i], conversion_movie(0x26), std::vector<std::string>(1, "true")) &&
            run(runtime, modes[i], conversion_movie(0x20), empty, 1009) &&
            run(runtime, modes[i], conversion_movie(0x21), empty, 1010);
        for (int file = 1; file < argc && passed; ++file)
        {
            passed = run(runtime, modes[i], read_movie(argv[file]), expected);
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

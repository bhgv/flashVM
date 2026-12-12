/* Copyright (c) 2026 bhgv
 * EN: Verify source-compiled E4X trace and native entries in SWF 9 playback.
 * RU: Проверить трассу E4X из исходника и машинные входы при SWF 9.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const char *const Expected[] = {
    "children|2|2|true", "desc|2|A<&|B", "attr|\"&<|2|2", "methods|2|2|2|1",
    "serialized|true|true", "list|2|two|true|xml|XMLList", "cast|true|true|true|",
    "write|new\"<&|42|keep|true", "delete|true|true|0|0|2", "parse-error|1090"
}; /* Each row comes from the source-compiled XML movie. / Строки фильма с XML из исходника. */


/* EN: Run image in an isolated context and require the selected execution engine.
 * RU: Запустить image в отдельном контексте с проверкой выбранного режима. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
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
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK &&
        output.lines == std::vector<std::string>(Expected, Expected + sizeof(Expected) / sizeof(*Expected)) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (passed)
    {
        std::printf("AVM2 XML mode %d on %s, %lu native entries\n", mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 XML mode %d returned %d\n", mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Read both Flex optimization variants supplied by the fixture build.
 * RU: Прочитать варианты оптимизации Flex, подготовленные сборкой теста. */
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
    for (int i = 1; i < argc && passed; ++i)
    {
        std::ifstream input(argv[i], std::ios::binary);
        const Bytes image((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        passed = verify(runtime, FVM_EXECUTION_INTERPRETER, image) && verify(runtime, FVM_EXECUTION_JIT, image);
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

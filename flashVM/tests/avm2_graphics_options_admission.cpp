/* Copyright (c) 2026 bhgv
 * EN: Assert static ABC admission failure for the new native SWF 10 option classes.
 * RU: Проверить статический отказ допуска ABC новых нативных классов SWF 10.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

namespace
{

/* EN: Reject the SWF 9 reference before any script trace, in both modes.
 * RU: Отклонить ролик SWF 9 до любого trace, в обоих режимах. */
bool rejected(FVM_Runtime *runtime, FVM_ExecutionMode mode, const avm2_test::Bytes &image)
{
    FVM_Context *context = 0;
    if (image.size() < 8 || image[3] != 9 || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    avm2_test::Trace output;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    const FVM_Result result = ready ? avm2_test::first_frame(image, output, context) : FVM_ERROR;
    const bool ok = result == FVM_UNSUPPORTED && output.lines.empty();
    std::printf("SWF9 Graphics option admission mode %d: %d (expected UNSUPPORTED)\n", mode, result);
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: ASC runner passes --unsupported-reference, movie, trace and frame count.
 * RU: ASC runner передаёт --unsupported-reference, ролик, trace и число кадров. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    if (argc != 5 || std::strcmp(argv[1], "--unsupported-reference") || std::strcmp(argv[4], "1"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const avm2_test::Bytes image((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (image.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = rejected(runtime, FVM_EXECUTION_INTERPRETER, image);
    const bool compiled = rejected(runtime, FVM_EXECUTION_JIT, image);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}

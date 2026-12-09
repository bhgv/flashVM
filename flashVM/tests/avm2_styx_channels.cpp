/* Copyright (c) 2026 bhgv
 * EN: Run an AVM2 script over the existing local StyxRPC Channel service.
 * RU: Исполнить скрипт AVM2 через существующую локальную службу Channel в StyxRPC.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;


/* EN: Build an ABC that constructs, sends, receives and closes a buffered Channel.
 * RU: Собрать ABC, который создаёт буферизованный Channel, пишет, читает и закрывает его. */
Bytes channel_script()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *strings[] = {"trace", "flashvm", "Channel", "send", "recv", "NOWAIT", "message", "close", "token"};
    u30(abc, sizeof(strings) / sizeof(*strings) + 1);
    for (size_t i = 0; i < sizeof(strings) / sizeof(*strings); ++i)
    {
        string(abc, strings[i]);
    }
    const unsigned char definitions[] = {
        3, 0x16, 0, 0x16, 2, 0, 8,
        0x07, 1, 1, 0x07, 2, 3, 0x07, 1, 4, 0x07, 1, 5, 0x07, 1, 6, 0x07, 1, 8, 0x07, 1, 9,
        1, 0, 0, 0, 0,
        0, 0, 1, 0, 0, 1
    };
    abc.insert(abc.end(), definitions, definitions + sizeof(definitions));
    const unsigned char code[] = {
        0xd0, 0x30,
        0x5d, 2, 0x24, 1, 0x4a, 2, 1, 0x80, 2, 0xd5,
        0x5d, 2, 0xd1, 0x66, 7, 0x4a, 2, 1, 0x80, 2, 0xd6,
        0x5d, 1, 0xd1, 0x2c, 7, 0x60, 2, 0x66, 5, 0x46, 3, 2, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x60, 2, 0x66, 5, 0x46, 4, 1, 0x4f, 1, 1,
        0xd1, 0x4f, 6, 0, 0xd2, 0x4f, 6, 0,
        0x47
    };
    body(abc, 0, 4, 3, 0, 1, code, sizeof(code));
    return abc;
}
}


/* EN: Require one round trip through the real private channel route.
 * RU: Проверить обмен через реальный маршрут частного канала. */
int main()
{
    const Bytes image = movie(channel_script(), 0);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK)
    {
        fvm_runtime_destroy(runtime);
        return EXIT_FAILURE;
    }
    Trace output;
    const FVM_Result result = first_frame(image, output, context);
    const bool success = result == FVM_OK && output.lines.size() == 2 &&
        output.lines[0] == "true" && output.lines[1] == "message";
    if (!success)
    {
        FVM_ExceptionInfo problem;
        if (fvm_exception_info(context, &problem) == FVM_OK)
        {
            std::fprintf(stderr, "%s %s\n", problem.operation, problem.message);
        }
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!success)
    {
        std::fprintf(stderr, "Channel playback returned %d with %lu trace lines\n",
                     result, static_cast<unsigned long>(output.lines.size()));
    }
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}

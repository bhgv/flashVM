/* Copyright (c) 2026 bhgv
 * EN: Verify memory Loader lifecycle and pixel output in both ABC engines.
 * RU: Проверить события Loader из памяти и пиксели в обоих режимах ABC.
 */
#include "avm2_fixture.hpp"
#include "flashvm/crash.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const char *const Expected[] = {
    "empty rejected", "swf|snapshot|true", "queued|true", "swf|open|true", "swf|progress|true",
    "child", "swf|init|true", "swf|complete", "bad|snapshot|true", "unload|true",
    "bad|open|true", "bad|progress|true", "bad|error|true", "png|snapshot|true", "png|open|true", "png|progress|true",
#ifdef FVM_HAS_IMAGE_CODECS
    "png|init|true", "png|complete", "unload|true"
#else
    "png|error|true"
#endif
};


/* EN: Select the child supplied to the same Loader lifecycle fixture.
 * RU: Выбрать дочерний фильм для одной проверки жизненного цикла Loader. */
enum Child
{
    OriginalChild,         /* Small primary Flex fixture. / Основной образец Flex. */
    LinkedScriptChild,     /* Native script and imported functions. / Скрипт и функции пакетов. */
    LinkedDocumentChild,   /* Native document and constructor. / Документ с конструктором. */
    LinkedDefaultsChild    /* Native document with optional parameters. / Документ с умолчаниями. */
};


/* EN: Admit the same Loader lifecycle for the original fixture or the linked
 * project. The child runs inside the existing open/progress/init sequence.
 * RU: Сверить общий жизненный цикл Loader для исходного образца или проекта.
 * Дочерний фильм выполняется между progress и init. */
std::vector<std::string> expected_trace(Child child)
{
    std::vector<std::string> expected(Expected, Expected + sizeof(Expected) / sizeof(*Expected));
    if (child != OriginalChild)
    {
        const char *const script[] = {"22", "3", "12.5"};
        const char *const document[] = {"22", "1"};
        const char *const defaults[] = {"4", "6", "14", "13", "21"};
        const char *const *values = child == LinkedScriptChild ? script :
            child == LinkedDefaultsChild ? defaults : document;
        const size_t count = child == LinkedScriptChild ? sizeof(script) / sizeof(*script) :
            child == LinkedDefaultsChild ? sizeof(defaults) / sizeof(*defaults) : sizeof(document) / sizeof(*document);
        const std::vector<std::string>::iterator item = std::find(expected.begin(), expected.end(), "child");
        if (item != expected.end())
        {
            expected.insert(expected.erase(item), values, values + count);
        }
    }
    return expected;
}


/* EN: Pump past all pending jobs, then compare the complete event and engine trace.
 * RU: Дождаться всех ожидающих задач, затем сверить события и режим исполнения. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, Child child)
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
        result = fvm_crash_configure(context, FVM_CRASH_BACKTRACE, 0, 0, 0);
    }
    if (result == FVM_OK)
    {
        result = first_frame(image, output, context);
    }
    for (unsigned tick = 0; result == FVM_OK && tick < 6; ++tick)
    {
        result = fvm_movieclip_advance(context, output.root, 1);
    }
    const std::vector<std::string> expected = expected_trace(child);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    std::printf("AVM2 loadBytes mode %d on %s, status %d, %s\n",
        mode, fvm_jit_backend_name(), result, passed ? "PASS" : "FAIL");
    if (!passed)
    {
        FVM_CrashFrame frame;
        for (size_t i = 0; fvm_crash_frame(context, i, &frame) == FVM_OK; ++i)
        {
            const unsigned opcode = frame.offset < frame.bytecode_size ?
                static_cast<const unsigned char *>(frame.bytecode)[frame.offset] : 0;
            std::fprintf(stderr, "%.*s line %lu offset %lu opcode %02x\n",
                static_cast<int>(frame.function_size), frame.function, frame.line, frame.offset, opcode);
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


/* EN: Take one or more source-built SWF 9 movies.
 * RU: Принять один или несколько фильмов SWF 9, собранных из исходников. */
int main(int argc, char **argv)
{
    Child child = OriginalChild;
    if (argc > 1 && !std::strcmp(argv[1], "--project"))
    {
        child = LinkedScriptChild;
    }
    if (argc > 1 && !std::strcmp(argv[1], "--document"))
    {
        child = LinkedDocumentChild;
    }
    if (argc > 1 && !std::strcmp(argv[1], "--defaults"))
    {
        child = LinkedDefaultsChild;
    }
    const int first = child == OriginalChild ? 1 : 2;
    if (argc == first)
    {
        return child == OriginalChild ? 77 : EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = true;
    for (int i = first; i < argc; ++i)
    {
        std::ifstream input(argv[i], std::ios::binary);
        const Bytes image((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        passed = verify(runtime, FVM_EXECUTION_INTERPRETER, image, child) &&
            verify(runtime, FVM_EXECUTION_JIT, image, child) &&
            passed;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

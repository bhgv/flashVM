/* Copyright (c) 2026 bhgv
 * EN: Check base event dispatch and the SWF 9 Stage path in interpreter and JIT.
 * RU: Проверить доставку базовых событий и путь к Stage SWF 9 в интерпретаторе и JIT.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/stage.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Construct Event and EventDispatcher directly in ABC for runs without Flex.
 * RU: Создать Event и EventDispatcher прямо в ABC для запуска без Flex. */
Bytes smoke_event()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Event", "EventDispatcher", "dispatchEvent", "type", "ping", "flash.events"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char qnames[] = {3, 0x16, 0, 0x16, 7, 0, 6, 7, 1, 1, 7, 2, 2, 7, 2, 3, 7, 1, 4, 7, 1, 5};
    abc.insert(abc.end(), qnames, qnames + sizeof(qnames));
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30, 0x60, 2, 0x2c, 6, 0x42, 1, 0xd5, /* e = new Event("ping"); */
        0x5d, 1, 0xd1, 0x66, 5,                    /* trace(e.type, ...); */
        0x60, 3, 0x42, 0, 0xd1, 0x46, 4, 1, 0x4f, 1, 2, 0x47
    };
    body(abc, 0, 4, 2, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}


/* EN: Check script trace, native viewport delivery and actual engine entries.
 * RU: Проверить трассу, доставку размеров области и реальные входы в машинный код. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, bool external)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    const char *const lines[] = {"stage true true true true true 128 64 24", "stageChild true true 0 true", "viewport noScale 640 480 1",
        "detached true true", "attached true true true", "captureStage probe 1 true true",
        "eventString [Event type=\"probe\" bubbles=true cancelable=true eventPhase=1]", "capturePanel 1 true",
        "target 2 true true true", "bubblePanel 3 true true", "bubbleStage 3 true", "result false true true true false",
        "keyString [KeyboardEvent type=\"keyDown\" bubbles=true cancelable=false eventPhase=2 "
        "charCode=65 keyCode=66 keyLocation=1 ctrlKey=true altKey=false shiftKey=true]",
        "keyClone true 65 90 91 2 false true false",
        "mouseString [MouseEvent type=\"mouseDown\" bubbles=true cancelable=false eventPhase=2 "
        "localX=8 localY=11 stageX=8 stageY=11 relatedObject=null ctrlKey=false altKey=true shiftKey=false "
        "buttonDown=true delta=-2]", "mouseClone true 8 3 4 20 35 2 false true false true true",
        "focusClone true true true 9", "focusFields true true false 4",
        "socketProgress socketData 0 0", "progressCopy true 224 1024 "
        "[ProgressEvent type=\"progress\" bubbles=false cancelable=true eventPhase=2 bytesLoaded=512 bytesTotal=2048]",
        "customString [Probe bubbles=true type=\"custom\" eventPhase=2]", "emptyFormat 1 [Empty]",
        "clone true true 2 false", "redispatch true true", "baseClone true probe true true true true false",
        "halt 2", "haltAfterTarget 2", "haltSibling true",
        "stageFrame true 2", "resize true 2 730 420"};
    const std::vector<std::string> expected = external ? std::vector<std::string>(lines, lines + sizeof(lines) / sizeof(*lines)) :
        std::vector<std::string>(1, "ping true");
    Trace output;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_stage_set_viewport(context, 640, 480) == FVM_OK;
    FVM_Result result = ready ? first_frame(image, output, context) : FVM_ERROR;
    if (external && result == FVM_OK)
    {
        /* EN: A listener installed by the first constructor receives the next tick.
         * RU: Слушатель из первого конструктора получает следующий тик. */
        result = output.lines.size() + 2 == expected.size() ? fvm_gc_collect(context, 0) : FVM_ERROR;
        if (result == FVM_OK)
        {
            result = fvm_movieclip_advance(context, output.root, 1);
        }
        if (result == FVM_OK)
        {
            result = fvm_stage_set_viewport(context, 730, 420);
        }
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (passed)
    {
        std::printf("AVM2 events mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 events mode %d failed with %d\n", mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Run the in-memory smoke test and any supplied Flex builds.
 * RU: Выполнить проверку в памяти и переданные сборки Flex. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; passed && i < sizeof(modes) / sizeof(*modes); ++i)
    {
        passed = verify(runtime, modes[i], smoke_event(), false);
        for (int file = 1; passed && file < argc; ++file)
        {
            std::ifstream input(argv[file], std::ios::binary);
            const std::istreambuf_iterator<char> start(input);
            const Bytes image(start, (std::istreambuf_iterator<char>()));
            passed = verify(runtime, modes[i], image, true);
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* Copyright (c) 2026 bhgv
 * EN: Start externally compiled SWF 9 document classes in the interpreter and JIT.
 * RU: Запустить классы документа внешней компиляции в интерпретаторе и JIT.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "../src/avm1/display_property_ids.h"
#include "../src/standard/movieclip_state.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Read an unmodified compiler artifact from the supplied test path.
 * RU: Прочитать исходный файл компилятора по указанному тестовому пути. */
Bytes read_swf(const char *path)
{
    std::ifstream file(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}


/* EN: Report the failed contract together with the requested execution mode.
 * RU: Сообщить о нарушенном контракте и запрошенном режиме исполнения. */
bool expect(bool condition, const char *description, FVM_ExecutionMode mode)
{
    if (!condition)
    {
        std::fprintf(stderr, "%s (mode %d, backend %s)\n", description, mode, fvm_jit_backend_name());
    }
    return condition;
}


/* EN: Build a test copy with a missing class or a second frame from the uncompressed original.
 * RU: Из несжатого оригинала сделать тестовую копию с отсутствующим классом или вторым кадром. */
bool variants(const Bytes &original, Bytes &unresolved, Bytes &loop)
{
    const char name[] = "demo.Main";
    const char missing[] = "None";
    unresolved = original;
    Bytes::iterator symbol = std::search(unresolved.begin(), unresolved.end(), name, name + sizeof(name));
    if (symbol == unresolved.end() || original.size() < 15 || original[0] != 'F')
    {
        return false;
    }
    std::copy(missing, missing + sizeof(missing), symbol + sizeof("demo.") - 1);
    loop = original;
    const size_t frame_count = 8 + (5 + 4 * (loop[8] >> 3) + 7) / 8 + 2;
    loop[frame_count] = 2;
    loop.insert(loop.end() - 2, 2, 0);
    loop[loop.size() - 4] = 1U << 6; /* An additional empty ShowFrame before End. */
    for (size_t byte = 0; byte < 4; ++byte)
    {
        loop[4 + byte] = static_cast<unsigned char>(loop.size() >> (8 * byte));
    }
    return true;
}


/* EN: Check class initialization order, the native clip, faults and restart in one context.
 * RU: Проверить порядок инициализации, нативный клип, ошибку и перезапуск в одном контексте. */
bool playback(FVM_Context *context, FVM_ExecutionMode mode, const Bytes &valid, const Bytes &fault,
              const Bytes &unresolved, const Bytes &loop)
{
    Trace output;
    FVM_Value x, thrown;
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    if (!expect(fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
            fvm_swf_inspect(&valid[0], valid.size(), &info) == FVM_OK && info.version == 9 &&
            first_frame(valid, output, context) == FVM_OK, "Cannot start external SWF 9", mode) ||
        !expect(output.lines.size() == 2 && output.lines[0] == "class initialized" &&
            output.lines[1] == "document ready 1 7" &&
            fvm_movieclip_get_action_property(context, output.root, FVM_AVM1_PROPERTY_X, &x) == FVM_OK &&
            x.type == FVM_VALUE_NUMBER && x.number == 7, "Wrong initializer order or native root state", mode))
    {
        return false;
    }
    FVM_Object *same = 0;
    if (!expect(fvm_swf_inspect(&unresolved[0], unresolved.size(), &info) == FVM_INVALID_ARGUMENT &&
            fvm_load_memory(context, &unresolved[0], unresolved.size()) == FVM_INVALID_ARGUMENT &&
            fvm_swf_root(context, &same) == FVM_OK && same == output.root,
            "Missing SymbolClass replaced the active movie", mode) ||
        !expect(fvm_movieclip_advance(context, output.root, 3) == FVM_OK && output.lines.size() == 2,
            "A repeated tick called the constructor again", mode) ||
        !expect(first_frame(loop, output, context) == FVM_OK && output.lines.size() == 4 &&
            fvm_movieclip_advance(context, output.root, 6) == FVM_OK && output.lines.size() == 4,
            "The constructor did not run exactly once across a rewound timeline", mode))
    {
        return false;
    }
    if (!expect(first_frame(fault, output, context) == FVM_EXCEPTION && output.lines.size() == 5 &&
            output.lines.back() == "constructor started" &&
            fvm_exception_get(context, &thrown) == FVM_OK && thrown.type == FVM_VALUE_STRING &&
            std::string(thrown.string, fvm_value_string_size(&thrown)) == "constructor failed" &&
            fvm_movieclip_advance(context, output.root, 1) == FVM_EXCEPTION && output.lines.size() == 5,
            "Constructor failure was lost or replayed", mode) ||
        !expect(fvm_exception_clear(context) == FVM_OK && first_frame(valid, output, context) == FVM_OK &&
            output.lines.size() == 7 && output.lines.back() == "document ready 1 7",
            "Reload did not reset document initialization", mode))
    {
        return false;
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    if (!expect(fvm_execution_get_stats(context, &stats) == FVM_OK, "Cannot read execution counters", mode))
    {
        return false;
    }
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    return expect(native ? stats.native_entries == 12 && stats.compiled_bodies == 12 :
        stats.native_entries == 0 && stats.interpreter_entries == 12,
        "Document initializers did not execute in the expected backend", mode);
}
}


/* EN: Run each playback case in fresh VM state with supplied fixture paths.
 * RU: Проверить оба режима на предоставленных файлах в новых контекстах VM. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        std::fputs("Expected original Main.swf and Fails.swf fixtures\n", stderr);
        return EXIT_FAILURE;
    }
    const Bytes valid = read_swf(argv[1]);
    const Bytes fault = read_swf(argv[2]);
    Bytes unresolved, loop;
    if (valid.empty() || fault.empty() || !variants(valid, unresolved, loop))
    {
        std::fputs("Could not read the Flex fixtures or derive the regression copies\n", stderr);
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    for (size_t i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i)
    {
        FVM_Runtime *runtime = 0;
        FVM_Context *context = 0;
        FVM_Config config;
        const bool passed = expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
            fvm_context_create(runtime, &context) == FVM_OK, "Cannot create FlashVM context", modes[i]) &&
            playback(context, modes[i], valid, fault, unresolved, loop);
        if (context)
        {
            fvm_context_destroy(context);
        }
        if (runtime)
        {
            fvm_runtime_destroy(runtime);
        }
        if (!passed)
        {
            return EXIT_FAILURE;
        }
    }
    std::printf("SWF 9 document playback passed on %s%s\n", fvm_jit_backend_name(),
                fvm_jit_available() ? " in the interpreter and native code" : " with interpreter fallback");
    return EXIT_SUCCESS;
}

/* Copyright (c) 2026 bhgv
 * EN: Check AVM2 timeline entry, callback order and frame addresses in both engines.
 * RU: Проверить вход в кадр, порядок обработчиков и адреса кадров в обоих режимах.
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


/* EN: Create a dependency-free SWF 9 that stops a clip and reads the event constant.
 * RU: Создать SWF 9 без внешних зависимостей для остановки клипа и чтения константы. */
Bytes smoke_movie()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "MovieClip", "stop", "currentFrame", "Event", "ENTER_FRAME",
        "flash.display", "flash.events"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char namespaces[] = {4, 0x16, 0, 0x16, 7, 0x16, 8, 0};
    abc.insert(abc.end(), namespaces, namespaces + sizeof(namespaces));
    u30(abc, 7);
    for (unsigned int i = 1; i < 7; ++i)
    {
        abc.push_back(7); /* QName with the appropriate public namespace. */
        abc.push_back(i == 2 ? 2 : i == 5 ? 3 : 1);
        abc.push_back(static_cast<unsigned char>(i));
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30, 0x60, 2, 0x42, 0, 0xd5, /* Construct the clip. */
        0xd1, 0x4f, 3, 0,                  /* clip.stop(); */
        0x5d, 1, 0xd1, 0x66, 4,            /* trace(clip.currentFrame, ...); */
        0x60, 5, 0x66, 6, 0x4f, 1, 2, 0x47
    };
    body(abc, 0, 3, 2, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}


/* EN: Read a little-endian tag length from a previously checked span.
 * RU: Прочитать длину тега little-endian из проверенного участка. */
unsigned long little(const Bytes &swf, size_t offset, size_t width)
{
    unsigned long value = 0;
    for (size_t i = 0; i < width; ++i)
    {
        value |= static_cast<unsigned long>(swf[offset + i]) << (8 * i);
    }
    return value;
}


/* EN: Keep the compiled document class and append three native timeline frames.
 * RU: Сохранить скомпилированный класс документа и добавить три нативных кадра. */
Bytes with_frames(const Bytes &compiled)
{
    if (compiled.size() < 15 || std::memcmp(&compiled[0], "FWS\x09", 4) != 0)
    {
        return Bytes();
    }
    const size_t start = 8 + (5 + 4 * (compiled[8] >> 3) + 7) / 8 + 4;
    if (start > compiled.size() || little(compiled, start - 2, 2) != 1)
    {
        return Bytes();
    }
    Bytes swf(compiled.begin(), compiled.begin() + start);
    size_t pos = start;
    while (compiled.size() - pos >= 2)
    {
        const size_t first = pos;
        const unsigned long header = little(compiled, pos, 2);
        const unsigned long type = header >> 6;
        if (type == 1)
        {
            swf[start - 2] = 3;
            const unsigned char opening[] = {'s', 't', 'a', 'r', 't', 0};
            const unsigned char middle[] = {'m', 'i', 'd', 'd', 'l', 'e', 0};
            tag(swf, 43, opening, sizeof(opening));
            tag(swf, 1);
            tag(swf, 43, middle, sizeof(middle));
            tag(swf, 1);
            tag(swf, 1);
            tag(swf, 0);
            for (size_t i = 0; i < 4; ++i)
            {
                swf[4 + i] = static_cast<unsigned char>(swf.size() >> (8 * i));
            }
            return swf;
        }
        pos += 2;
        unsigned long size = header & 63U;
        if (size == 63)
        {
            if (compiled.size() - pos < 4)
            {
                return Bytes();
            }
            size = little(compiled, pos, 4);
            pos += 4;
        }
        if (!type || size > compiled.size() - pos)
        {
            return Bytes();
        }
        if (type != 43)
        {
            /* Flex's synthetic label is replaced by the test label. */
            swf.insert(swf.end(), compiled.begin() + first, compiled.begin() + pos + size);
        }
        pos += size;
    }
    return Bytes();
}


/* EN: Run one movie, force collection between ticks and check actual native entries.
 * RU: Запустить фильм, собрать мусор между тиками и проверить входы в машинный код. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, bool external)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    const char *const lines[] = {"rejected 2109", "init 1 3 start true",
        "once enterFrame true true 2 false false", "tick 1 1 start", "script 1",
        "missing 2109 1", "shape true true", "tick 2 1 start", "tick 3 2 middle",
        "script 2", "tick 4 3 middle", "removed true", "script 3", "script 2", "script 1", "wrapped 1"};
    const std::vector<std::string> expected = external ?
        std::vector<std::string>(lines, lines + sizeof(lines) / sizeof(*lines)) :
        std::vector<std::string>(1, "1 enterFrame");
    Trace output;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    FVM_Result result = ready ? first_frame(image, output, context) : FVM_ERROR;
    for (unsigned int tick = 1; external && result == FVM_OK && tick < 8; ++tick)
    {
        result = fvm_gc_collect(context, 0);
        if (result == FVM_OK)
        {
            result = fvm_movieclip_advance(context, output.root, 1);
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
        std::printf("AVM2 timeline mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 timeline mode %d failed with %d\n", mode, result);
        for (size_t i = 0; ready && i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Run the small ABC and any source-built SWF files passed on the command line.
 * RU: Запустить компактный ABC и собранные из исходника SWF из командной строки. */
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
        passed = verify(runtime, modes[i], smoke_movie(), false);
        for (int file = 1; file < argc && passed; ++file)
        {
            std::ifstream input(argv[file], std::ios::binary);
            const std::istreambuf_iterator<char> start(input);
            const Bytes compiled(start, (std::istreambuf_iterator<char>()));
            passed = verify(runtime, modes[i], with_frames(compiled), true);
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

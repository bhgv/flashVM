/* Copyright (c) 2026 bhgv
 * EN: Check SWF 9 scene metadata admission and source-built scene navigation in both engines.
 * RU: Проверить приём метаданных сцен SWF 9 и навигацию в обоих режимах на фильмах из исходника.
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

const unsigned int Frames = 133; /* Scene offsets and label positions cross the one-byte boundary. */
const unsigned int Outro = 129;  /* Zero-based second-scene offset. */


/* EN: Read a checked little-endian fixture field.
 * RU: Прочитать проверенное поле фикстуры в порядке little-endian. */
unsigned long little(const Bytes &swf, size_t offset, size_t width)
{
    unsigned long value = 0;
    for (size_t i = 0; i < width; ++i)
    {
        value |= static_cast<unsigned long>(swf[offset + i]) << (8 * i);
    }
    return value;
}


/* EN: Append a zero-based frame offset followed by a terminated name.
 * RU: Дописать смещение кадра с нуля и имя с терминатором. */
void named(Bytes &payload, unsigned int frame, const char *name)
{
    u30(payload, frame);
    payload.insert(payload.end(), name, name + std::strlen(name) + 1);
}


/* EN: Encode intentionally unordered metadata and one duplicate ordinary frame label.
 * RU: Закодировать записи вне порядка и метку, продублированную обычным тегом. */
Bytes scene_data()
{
    Bytes payload;
    u30(payload, 2);
    named(payload, Outro, "Outro");
    named(payload, 0, "Intro");
    u30(payload, 2);
    named(payload, Outro, "second");
    named(payload, 0, "opening");
    return payload;
}


/* EN: Keep the compiler's root declarations and supply the authored multi-scene frames.
 * RU: Сохранить объявления корня, добавив кадры авторских сцен. */
Bytes with_scenes(const Bytes &compiled, const Bytes &payload, bool duplicate)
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
    Bytes image(compiled.begin(), compiled.begin() + start);
    size_t cursor = start;
    while (compiled.size() - cursor >= 2)
    {
        const size_t first = cursor;
        const unsigned long header = little(compiled, cursor, 2);
        cursor += 2;
        const unsigned long id = header >> 6;
        if (id == 1)
        {
            image[start - 2] = Frames;
            tag(image, 86, payload.empty() ? 0 : &payload[0], payload.size());
            if (duplicate)
            {
                tag(image, 86, &payload[0], payload.size());
            }
            const unsigned char same_label[] = "opening";
            const unsigned char frame_label[] = "last";
            for (unsigned int frame = 0; frame < Frames; ++frame)
            {
                if (!frame)
                {
                    tag(image, 43, same_label, sizeof(same_label));
                }
                if (frame == Outro + 2)
                {
                    tag(image, 43, frame_label, sizeof(frame_label));
                }
                tag(image, 1);
            }
            tag(image, 0);
            for (size_t i = 0; i < 4; ++i)
            {
                image[4 + i] = static_cast<unsigned char>(image.size() >> (8 * i));
            }
            return image;
        }
        unsigned long bytes = header & 63U;
        if (bytes == 63)
        {
            if (compiled.size() - cursor < 4)
            {
                return Bytes();
            }
            bytes = little(compiled, cursor, 4);
            cursor += 4;
        }
        if (!id || bytes > compiled.size() - cursor)
        {
            return Bytes();
        }
        if (id != 43 && id != 86)
        {
            image.insert(image.end(), compiled.begin() + first, compiled.begin() + cursor + bytes);
        }
        cursor += bytes;
    }
    return Bytes();
}


/* EN: Check the real public loader without a compiler or any fixture files.
 * RU: Проверить публичный загрузчик без компилятора и файлов фикстур. */
bool inspect_tags(FVM_Runtime *runtime)
{
    const unsigned char stub[] = {'F', 'W', 'S', 9, 24, 0, 0, 0, 8, 0, 0, 12, 1, 0,
        0x44, 0x11, 8, 0, 0, 0, 0x40, 0, 0, 0};
    const Bytes source(stub, stub + sizeof(stub));
    const Bytes valid = scene_data();
    const unsigned char invalid_word[] = {1, 0x80, 0x80, 0x80, 0x80, 0x10, 0, 0};
    const unsigned char invalid_offset[] = {0, 1, Frames, 1, 'x', 0};
    const unsigned char invalid_text[] = {0, 1, 1, 0xc3, 0x28, 0};
    const unsigned char trailing[] = {0, 0, 0};
    const Bytes cases[] = {valid, Bytes(valid.begin(), valid.end() - 1),
        Bytes(invalid_word, invalid_word + sizeof(invalid_word)),
        Bytes(invalid_offset, invalid_offset + sizeof(invalid_offset)),
        Bytes(invalid_text, invalid_text + sizeof(invalid_text)), Bytes(trailing, trailing + sizeof(trailing)), valid};
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    bool passed = true;
    for (size_t i = 0; passed && i < sizeof(cases) / sizeof(*cases); ++i)
    {
        const Bytes image = with_scenes(source, cases[i], i == 6);
        const FVM_Result expected = i ? FVM_INVALID_ARGUMENT : FVM_OK;
        const FVM_Result got = fvm_load_memory(context, &image[0], image.size());
        passed = got == expected;
        if (!passed)
        {
            std::fprintf(stderr, "Scene tag case %lu returned %d\n", static_cast<unsigned long>(i), got);
        }
    }
    fvm_context_destroy(context);
    return passed;
}


/* EN: Compare script-visible frames and scene values through collections between ticks.
 * RU: Сравнить кадры и значения сцен, запуская сборку мусора между тиками. */
bool play(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    const char *const lines[] = {"scenes 2 Intro 129 Outro 4 133 133 local 4", "label 1 second", "label 3 last",
        "snapshot 0 2 1 1 opening opening", "middle 2 Outro second null", "missing 2109",
        "ending 3 last last", "intro 1 Outro second", "middle 2 Outro second null", "missing 2109",
        "ending 3 last last", "intro 1 Outro second", "back Intro 1 opening"};
    const std::vector<std::string> expected(lines, lines + sizeof(lines) / sizeof(*lines));
    Trace output;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    FVM_Result result = ready ? first_frame(image, output, context) : FVM_ERROR;
    for (unsigned int tick = 1; result == FVM_OK && tick < 7; ++tick)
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
        std::printf("AVM2 scenes mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 scenes mode %d failed with %d\n", mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Validate metadata and play all optional source-built scene fixtures.
 * RU: Проверить метаданные и воспроизвести все переданные фильмы из исходников. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = inspect_tags(runtime);
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    for (int file = 1; passed && file < argc; ++file)
    {
        std::ifstream input(argv[file], std::ios::binary);
        const std::istreambuf_iterator<char> start(input);
        const Bytes compiled(start, (std::istreambuf_iterator<char>()));
        const Bytes image = with_scenes(compiled, scene_data(), false);
        for (size_t i = 0; passed && i < sizeof(modes) / sizeof(*modes); ++i)
        {
            passed = play(runtime, modes[i], image);
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* Copyright (c) 2026 bhgv
 * EN: Check AVM2 timeline entry, callback order and frame addresses in both engines.
 * RU: Проверить вход в кадр, порядок обработчиков и адреса кадров в обоих режимах.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/avm1_data.h"
#include "flashvm/swf.h"
#include "flashvm/jit.h"
#include "flashvm/standard_text.h"
#include <cstdio>
#include <cctype>
#include <cmath>
#include <limits>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iterator>
#include <new>

namespace
{
using namespace avm2_test;
const unsigned TimelineTicks = 8; /* Ticks in the authored Timeline fixture. */
const unsigned ReferenceTicksLimit = 1000; /* Bound a single external trace check. */


/* EN: Accumulate CPU seconds across validated runs of the source-built timeline.
 * RU: Суммировать процессорное время проверенных прогонов таймлайна из исходника. */
struct Timing
{
    double startup;  /* Create and configure one movie context. */
    double open;     /* Read the memory image and run the first frame. */
    double advance;  /* Advance the root timeline by one tick. */
    double collect;  /* Run one foreground collection between ticks. */
    unsigned movies; /* Successfully measured first frames. */
    unsigned ticks;  /* Successfully measured advances and collections. */
};


/* EN: Accumulate the interval since start. False means the CPU clock failed.
 * RU: Прибавить интервал с start. False означает сбой процессорных часов. */
bool accumulate(std::clock_t start, double &total)
{
    const std::clock_t end = std::clock();
    if (start == std::clock_t(-1) || end == std::clock_t(-1) || end < start)
    {
        return false;
    }
    total += static_cast<double>(end - start) / CLOCKS_PER_SEC;
    return true;
}


/* EN: Create a dependency-free SWF 9 that stops a clip and reads the event constant.
 * RU: Создать SWF 9 без внешних зависимостей для остановки клипа и чтения константы. */
Bytes smoke_movie()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "MovieClip", "stop", "currentFrame", "Event", "ENTER_FRAME",
        "flash.display", "flash.events", "FRAME_CONSTRUCTED", "EXIT_FRAME"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char namespaces[] = {4, 0x16, 0, 0x16, 7, 0x16, 8, 0};
    abc.insert(abc.end(), namespaces, namespaces + sizeof(namespaces));
    u30(abc, 9);
    for (unsigned int i = 1; i < 9; ++i)
    {
        abc.push_back(7); /* QName with the appropriate public namespace. */
        abc.push_back(i == 2 ? 2 : i == 5 ? 3 : 1);
        abc.push_back(static_cast<unsigned char>(i > 6 ? i + 2 : i));
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30, 0x60, 2, 0x42, 0, 0xd5, /* Construct the clip. */
        0xd1, 0x4f, 3, 0,                 /* clip.stop(); */
        0x5d, 1, 0xd1, 0x66, 4,           /* trace(clip.currentFrame, ...); */
        0x60, 5, 0x66, 6, 0x60, 5, 0x66, 7, 0x60, 5, 0x66, 8, 0x4f, 1, 4, 0x47
    };
    body(abc, 0, 5, 2, 0, 1, code, sizeof(code));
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


#include "avm2_timeline_services.inc"


/* EN: Recognize decimal token starts, excluding digits embedded in identifiers.
 * RU: Распознать начало десятичного числа, кроме цифр в идентификаторах. */
bool number_start(const char *begin, const char *at)
{
    if (at != begin && (std::isalnum(static_cast<unsigned char>(at[-1])) || at[-1] == '_'))
    {
        return false;
    }
    const char first = *at;
    if (std::isdigit(static_cast<unsigned char>(first)))
    {
        return true;
    }
    if (first == '+' || first == '-')
    {
        ++at;
    }
    return std::isdigit(static_cast<unsigned char>(*at)) ||
        (*at == '.' && std::isdigit(static_cast<unsigned char>(at[1])));
}


/* EN: Compare finite decimal tokens with 1e-6 relative/absolute tolerance;
 * whitespace, punctuation, names and nonnumeric values must match exactly.
 * This opt-in path is for independent binary32 numeric reference traces,
 * not the exact local regressions.
 * RU: Сравнить конечные десятичные числа с относительным/абсолютным допуском
 * 1e-6; пробелы, знаки, имена и нечисловые значения должны совпасть точно.
 * Путь включается для независимых числовых эталонов binary32, не для
 * точных локальных регрессий. */
bool numeric_line(const std::string &actual, const std::string &expected)
{
    const char *a = actual.c_str(), *b = expected.c_str();
    while (*a && *b)
    {
        if (number_start(actual.c_str(), a) && number_start(expected.c_str(), b))
        {
            char *end_a = 0, *end_b = 0;
            const double x = std::strtod(a, &end_a), y = std::strtod(b, &end_b);
            const double magnitude = std::fabs(y) > 1 ? std::fabs(y) : 1;
            if (end_a == a || end_b == b ||
                !(std::fabs(x) <= std::numeric_limits<double>::max()) ||
                !(std::fabs(y) <= std::numeric_limits<double>::max()) ||
                !(std::fabs(x - y) <= 1e-6 * magnitude))
            {
                return false;
            }
            a = end_a;
            b = end_b;
        }
        else if (*a++ != *b++)
        {
            return false;
        }
    }
    return *a == *b;
}


/* EN: Compare trace callbacks with a reference file as printed lines, including blank lines.
 * RU: Сравнить сообщения trace с эталоном построчно, включая пустые строки. */
bool matches_lines(const std::vector<std::string> &messages, const std::vector<std::string> &expected, bool numeric)
{
    size_t entry = 0;
    for (size_t i = 0; i < messages.size(); ++i)
    {
        const std::string &message = messages[i];
        size_t first = 0;
        for (;;)
        {
            const size_t end = message.find('\n', first);
            const size_t length = end == std::string::npos ? message.size() - first : end - first;
            if (entry == expected.size())
            {
                return false;
            }
            const bool equal = numeric ? numeric_line(message.substr(first, length), expected[entry]) :
                message.compare(first, length, expected[entry]) == 0;
            if (!equal)
            {
                std::fprintf(stderr, "Reference mismatch line %lu: expected '%s', got '%s'\n",
                    static_cast<unsigned long>(entry + 1), expected[entry].c_str(),
                    message.substr(first, length).c_str());
                return false;
            }
            ++entry;
            if (end == std::string::npos)
            {
                break;
            }
            first = end + 1;
        }
    }
    return entry == expected.size();
}


/* EN: Check a movie's trace and native entries. Borrow expected and optional benchmark storage.
 * RU: Проверить трассу и входы в машинный код. Заимствовать expected и необязательные замеры. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
            const std::vector<std::string> &expected, unsigned ticks, Timing *timing = 0, bool services = false,
            bool reference_lines = false, bool numeric = false, const Bytes *font = 0,
            const FVM_AIRProfile *air = 0)
{
    FVM_Context *context = 0;
    const std::clock_t startup = timing ? std::clock() : 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    unsigned int sent = 0, released = 0;
    const bool ready = (!font || (!font->empty() && fvm_standard_text_register_font(context, "Mono", &(*font)[0], font->size(), 0) == FVM_OK)) && (!services || (fvm_swf_set_library_reader(context, "/", service_source, 0) == FVM_OK &&
        fvm_swf_set_library_stream_reader(context, service_stream, &released) == FVM_OK &&
        fvm_avm1_set_data_request_ex(context, service_request, &sent) == FVM_OK)) &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    bool measured = !timing || accumulate(startup, timing->startup);
    const std::clock_t open = timing ? std::clock() : 0;
    FVM_Result result = ready ? first_frame(image, output, context, air) : FVM_ERROR;
    measured = measured && (!timing || accumulate(open, timing->open));
    for (unsigned tick = 1; result == FVM_OK && tick < ticks; ++tick)
    {
        const std::clock_t gc = timing ? std::clock() : 0;
        result = fvm_gc_collect(context, 0);
        measured = measured && (!timing || accumulate(gc, timing->collect));
        if (result == FVM_OK)
        {
            const std::clock_t advance = timing ? std::clock() : 0;
            result = fvm_movieclip_advance(context, output.root, 1);
            measured = measured && (!timing || accumulate(advance, timing->advance));
        }
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool matches = reference_lines ? matches_lines(output.lines, expected, numeric) : output.lines == expected;
    const bool passed = measured && result == FVM_OK && matches && (!services || (sent == 1 && released == 4)) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (passed && timing)
    {
        ++timing->movies;
        timing->ticks += ticks - 1;
    }
    else if (passed)
    {
        std::printf("AVM2 timeline mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
        if (numeric)
        {
            std::printf("Numeric reference matched %lu lines (finite 1e-6 tolerance)\n",
                static_cast<unsigned long>(expected.size()));
        }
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


/* EN: Read a counted SWF and its independent line trace. Check both engines over ticks.
 * RU: Прочитать SWF и независимую эталонную трассу. Проверить оба движка за ticks тиков. */
bool reference(FVM_Runtime *runtime, const char *movie_path, const char *trace_path, const char *count,
               bool services, bool numeric, const char *font_path = 0, const FVM_AIRProfile *air = 0)
{
    char *end = 0;
    const unsigned long ticks = std::strtoul(count, &end, 10);
    std::ifstream movie_file(movie_path, std::ios::binary);
    std::ifstream trace_file(trace_path);
    if (!movie_file || !trace_file || *end || !ticks || ticks > ReferenceTicksLimit)
    {
        std::fprintf(stderr, "Invalid reference movie, trace or tick count\n");
        return false;
    }
    const std::istreambuf_iterator<char> start(movie_file);
    const Bytes movie(start, (std::istreambuf_iterator<char>()));
    std::vector<std::string> expect;
    std::string line;
    while (std::getline(trace_file, line))
    {
        if (!line.empty() && line[line.size() - 1] == '\r')
        {
            line.resize(line.size() - 1);
        }
        expect.push_back(line);
    }
    Bytes font;
    if (font_path) {
        std::ifstream input(font_path, std::ios::binary);
        if (!input) return false;
        font.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    }
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, movie, expect, ticks, 0, services, true, numeric, font_path ? &font : 0, air);
    const bool compiled = verify(runtime, FVM_EXECUTION_JIT, movie, expect, ticks, 0, services, true, numeric, font_path ? &font : 0, air);
    return interpreted && compiled;
}
}


/* EN: Run the small ABC and any source-built SWF files passed on the command line.
 * RU: Запустить компактный ABC и собранные из исходника SWF из командной строки. */
int main(int argc, char **argv)
{
    const bool benchmark = argc > 1 && !std::strcmp(argv[1], "--benchmark");
    if (benchmark && argc < 3)
    {
        std::fprintf(stderr, "--benchmark requires at least one source-built Timeline SWF\n");
        return EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    if (argc > 1 && !std::strcmp(argv[1], "--reference-air"))
    {
        const FVM_AIRProfile profiles[] = {FVM_AIR_33_1, FVM_AIR_50, FVM_AIR_51};
        const char *const versions[] = {"44", "50", "51"};
        bool passed = false;
        for (size_t i = 0; argc == 6 && i < sizeof(profiles)/sizeof(profiles[0]); ++i)
        {
            if (!std::strcmp(argv[2], versions[i]))
            {
                passed = reference(runtime, argv[3], argv[4], argv[5], false, false, 0, profiles+i);
                break;
            }
        }
        fvm_runtime_destroy(runtime);
        return passed ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    const bool services = argc > 1 && !std::strcmp(argv[1], "--service-reference");
    const bool numeric = argc > 1 && !std::strcmp(argv[1], "--numeric-reference");
    const bool with_font = argc > 1 && !std::strcmp(argv[1], "--reference-font");
    if (argc > 1 && (services || numeric || with_font || !std::strcmp(argv[1], "--reference")))
    {
        const bool passed = argc == (with_font ? 6 : 5) && reference(runtime, argv[2], argv[3], argv[4], services, numeric, with_font ? argv[5] : 0);
        fvm_runtime_destroy(runtime);
        return passed ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    const std::vector<std::string> smoke(1, "1 enterFrame frameConstructed exitFrame");
    const char *const lines[] = {"rejected 2109", "phase true 1 3", "init 1 3 start true",
        "frameConstructed true true 2 false false", "detached frameConstructed true true true",
        "script 1", "missing 2109 1", "exitFrame true true 2 false false", "detached exitFrame true true true",
        "once enterFrame true true 2 false false", "tick 1 1 start",
        "detached enterFrame true true true", "weak live true", "shape true true", "tick 2 1 start", "script 2", "deferred 2",
        "script 3", "script 2", "tick 3 1 start", "script 1", "wrapped 1", "tick 4 1 start", "removed true"};
    const std::vector<std::string> expected(lines, lines + sizeof(lines) / sizeof(*lines));
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = numeric_line("x=-12.5; y=1e2", "x=-12.500001; y=100") &&
        !numeric_line("x=12", "x=13") && !numeric_line("false 1", "true 1") &&
        !numeric_line("Matrix4D", "Matrix3D") && !numeric_line("x=1 y=2", "x=1");
    for (size_t i = 0; passed && i < sizeof(modes) / sizeof(*modes); ++i)
    {
        passed = verify(runtime, modes[i], smoke_movie(), smoke, 1);
        Timing timing = {};
        for (int file = benchmark ? 2 : 1; file < argc && passed; ++file)
        {
            std::ifstream input(argv[file], std::ios::binary);
            const std::istreambuf_iterator<char> start(input);
            const Bytes compiled(start, (std::istreambuf_iterator<char>()));
            const Bytes image = with_frames(compiled);
            const unsigned samples = benchmark ? 100 : 1;
            for (unsigned sample = 0; sample < samples && passed; ++sample)
            {
                passed = verify(runtime, modes[i], image, expected, TimelineTicks, benchmark ? &timing : 0);
            }
        }
        if (passed && benchmark)
        {
            std::printf("Mode %d: %.2f microseconds CPU to create and configure a context (%u runs)\n",
                modes[i], 1e6 * timing.startup / timing.movies, timing.movies);
            std::printf("Mode %d: %.2f microseconds CPU to open (%u runs), advance %.2f, collect %.2f (%u ticks)\n",
                modes[i], 1e6 * timing.open / timing.movies, timing.movies,
                1e6 * timing.advance / timing.ticks, 1e6 * timing.collect / timing.ticks, timing.ticks);
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

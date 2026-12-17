/* Copyright (c) 2026 bhgv
 * EN: Exercise AVM2 Date through raw ABC and optimized or plain SWF 9 movies.
 * RU: Проверить Date AVM2 через ABC и фильмы SWF 9 с оптимизацией и без.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Assemble ABC that constructs a Date and reads its timestamp.
 * RU: Собрать ABC для создания Date и чтения времени. */
Bytes date_movie()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Date", "getTime"};
    const size_t count = sizeof(names) / sizeof(*names);
    u30(abc, static_cast<unsigned long>(count + 1));
    for (size_t i = 0; i < count; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {2, 0x16, 0, 0};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, 4);
    for (unsigned long i = 1; i < 4; ++i)
    {
        abc.push_back(7); /* Public QName. */
        abc.push_back(1);
        u30(abc, i);
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30, 0x5d, 1,                              /* trace receiver. */
        0x60, 2, 0x24, 0xff, 0x42, 1, 0x46, 3, 0,       /* new Date(-1).getTime(). */
        0x4f, 1, 1, 0x47
    };
    body(abc, 0, 3, 1, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}


/* EN: Map a UTC sample on the 15th at noon to the host's local offset.
 * RU: Сопоставить 15-е число в полдень UTC с местным смещением системы. */
int expected_zone(std::time_t timestamp)
{
    const std::tm *local = std::localtime(&timestamp);
    return local ? (15 - local->tm_mday) * 1440 + (12 - local->tm_hour) * 60 - local->tm_min : 0;
}


/* EN: Provide known timezone oracles with a libc fallback for other environments.
 * RU: Выдать известные эталоны часовых поясов с расчётом libc для остальных. */
void expected_zones(char *out)
{
    const char *tz = std::getenv("TZ");
    if (tz && !std::strcmp(tz, "EST5EDT,M3.2.0/2,M11.1.0/2"))
    {
        std::strcpy(out, "zones 300 240");
    }
    else if (tz && !std::strcmp(tz, "UTC0"))
    {
        std::strcpy(out, "zones 0 0");
    }
    else
    {
        std::sprintf(out, "zones %d %d", expected_zone(947937600), expected_zone(963662400));
    }
}


/* EN: Check exact trace, chosen execution mode and post-execution collection.
 * RU: Сверить вывод, выбранный режим и сборку мусора после исполнения. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
            const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace trace;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result result = ready ? first_frame(image, trace, context) : FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK && trace.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries) &&
        fvm_gc_collect(context, 0) == FVM_OK;
    if (passed)
    {
        std::printf("AVM2 Date mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 Date mode %d failed with %d\n", mode, result);
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Run raw ABC and every source-built SWF path passed in argv.
 * RU: Выполнить ABC и каждый SWF, собранный из исходников и переданный через argv. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    char zones[64];
    expected_zones(zones);
    const char *const lines[] = {
        "leap true 951827696789 2000 1 29 12 34 56 789 2 946684800000",
        "text Tue Feb 29 12:34:56 2000 UTC true true",
        "local 2000 1 29 12 34 true true",
        "negative -1 1969 11 31 23 59 59 999", "normalized 946684800000 -2208988800000", zones,
        "setters 2000 2 2 9 30 45 50", "rollover 2001 0 31 29 59 500",
        "set-time -1 999", "readonly 1074", "recover true true 951782400000",
        "invalid Invalid Date Invalid Date", "local carry 2001 11 2 0 2 4 1 999 true",
        "UTC carry 2000 0 1 6 1 7", "Date length 1074 7",
        "local properties 2004 2 1 1 0 59 0 999", "UTC properties 1998 11 31 1 0 0 1",
        "parse true true true 0 true true 0",
        "local-text 1974 10 30 0 Sat Nov 30 1974 Sat Nov 30 1974",
        "time-text 13:04:05 GMT Tue Feb 29 2000 01:04:05 PM 01:04:05 PM",
        "amf3-wire 9,5,1,8,1,0,0,0,0,0,0,0,0,8,2", "amf3-date true true 0",
        "amf0-wire 11,0,0,0,0,0,0,0,0,0,0", "amf0-date true 1970 0",
        "amf0-date-copy true 0 0", "amf3-ref-error 2004 0"
    };
    const std::vector<std::string> expected(lines, lines + sizeof(lines) / sizeof(*lines));
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes) && passed; ++i)
    {
        passed = verify(runtime, modes[i], date_movie(), std::vector<std::string>(1, "-1"));
        for (int file = 1; file < argc && passed; ++file)
        {
            std::ifstream input(argv[file], std::ios::binary);
            const std::istreambuf_iterator<char> start(input);
            const Bytes image(start, (std::istreambuf_iterator<char>()));
            passed = verify(runtime, modes[i], image, expected);
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* Copyright (c) 2026 bhgv
 * EN: Independent ASC StageVideo event fixture in interpreter and JIT modes.
 * RU: Независимый пример ASC событий StageVideo в интерпретаторе и JIT.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage_video.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Reject the fixture at load under old profile or container; no execution.
 * RU: Отклонить пример при загрузке со старым профилем или контейнером, без исполнения. */
bool deny(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film,
          FVM_AVM2ApiProfile profile)
{
    FVM_Context *context = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, engine, 0) == FVM_OK &&
        fvm_load_memory(context, &film[0], film.size()) == FVM_UNSUPPORTED &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        !stats.interpreter_entries && !stats.native_entries;
    fvm_context_destroy(context);
    return ok;
}


/* EN: Run real ABC and check owner boundary delivery, duplicates, GC and
 * the independent context. initial_count selects availability on first render.
 * RU: Исполнить ABC и проверить доставку на границе владельца, повторы, GC и
 * независимый контекст; initial_count задаёт начальную доступность. */
bool play(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film,
          const std::vector<std::string> &expected, unsigned int initial_count)
{
    FVM_Context *context = 0, *other = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    Trace trace;
    unsigned int count = 77;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_create(runtime, &other) == FVM_OK &&
        fvm_execution_set_mode(context, engine, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_stage_video_configure(context, initial_count) == FVM_OK &&
        fvm_stage_video_count(other, &count) == FVM_OK && count == 0 &&
        first_frame(film, trace, context) == FVM_OK && trace.lines.size() == 6 &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 7 &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 7;
    const unsigned int next_count = initial_count ? 0 : 2;
    ok = ok && fvm_stage_video_configure(context, next_count) == FVM_OK &&
        trace.lines.size() == 7 && fvm_stage_prepare_render(context) == FVM_OK &&
        trace.lines.size() == 8 && fvm_stage_prepare_render(context) == FVM_OK &&
        trace.lines.size() == 8 &&
        fvm_stage_video_configure(context, initial_count ? 0 : 1) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 8;
    /* EN: Intermediate states before a render do not generate notifications.
     * RU: Промежуточные состояния перед выводом не создают уведомлений. */
    ok = ok && fvm_stage_video_configure(context, initial_count ? 1 : 0) == FVM_OK &&
        fvm_stage_video_configure(context, initial_count ? 0 : 2) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 8 &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_video_configure(context, initial_count) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 9 &&
        fvm_stage_prepare_render(context) == FVM_OK;
    std::vector<std::string> wanted(expected);
    if (initial_count)
    {
        wanted[6] = wanted[8] = expected[7];
        wanted[7] = expected[6];
    }
    ok = ok && trace.lines == wanted && fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (engine == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    if (ok)
    {
        std::printf("PASS StageVideo events engine=%d initial=%u native=%lu fallback=%lu\n",
            engine, initial_count, static_cast<unsigned long>(stats.native_entries),
            static_cast<unsigned long>(stats.fallbacks));
    }
    else
    {
        std::fprintf(stderr, "StageVideo events engine=%d initial=%u got %lu lines\n",
            engine, initial_count, static_cast<unsigned long>(trace.lines.size()));
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    fvm_context_destroy(other);
    return ok;
}
}


/* EN: Source runner supplies movie and trace, or skips if no inputs.
 * RU: Раннер передаёт фильм и трассу; без входных данных — пропуск. */
int main(int argc, char **argv)
{
    if (argc != 5 || std::strcmp(argv[4], "1"))
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    const bool old = !std::strcmp(argv[1], "--unsupported-reference");
    if (!old && std::strcmp(argv[1], "--reference"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes film(start, std::istreambuf_iterator<char>());
    std::ifstream trace(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(trace, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || (old ? film[3] != 10 : (film[3] != 11 && film[3] != 12)) || expected.size() != 9 ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile excluded[] = {FVM_AVM2_API_FP9, FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1};
    const FVM_ExecutionMode engines[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool ok = true;
    for (size_t i = 0; i < sizeof(engines) / sizeof(*engines); ++i)
    {
        for (size_t j = 0; j < sizeof(excluded) / sizeof(*excluded); ++j)
        {
            ok = deny(runtime, engines[i], film, excluded[j]) && ok;
        }
        if (old)
        {
            ok = deny(runtime, engines[i], film, FVM_AVM2_API_AUTO) && ok;
        }
        else
        {
            ok = play(runtime, engines[i], film, expected, 0) && ok;
            ok = play(runtime, engines[i], film, expected, 1) && ok;
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

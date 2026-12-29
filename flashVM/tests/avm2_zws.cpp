/* Copyright (c) 2026 bhgv
 * EN: Source-built document in three SWF encodings, malformed load rollback.
 * RU: Документ из исходника в трёх кодировках SWF, откат неверной загрузки.
 */
#include "avm2_fixture.hpp"
#include "flashvm/air.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/movieclip.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

/* EN: Read a temporary counted test movie; return empty on failed open.
 * RU: Прочитать временный фильм, при ошибке открытия вернуть пустой массив. */
Bytes read_file(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    return Bytes(start, std::istreambuf_iterator<char>());
}

/* EN: Compare decoded container metadata without comparing compressed sizes.
 * RU: Сравнить метаданные распакованного контейнера, не размеры сжатого. */
bool same_info(const FVM_SWFInfo &a, const FVM_SWFInfo &b)
{
    return a.version == b.version && a.frame_count == b.frame_count &&
        a.frame_rate_fixed8 == b.frame_rate_fixed8 && a.declared_length == b.declared_length &&
        a.tag_count == b.tag_count && a.action_tag_count == b.action_tag_count;
}


/* EN: Check both selected values and the exact positions of all side effects.
 * RU: Сверить значения и точные позиции всех побочных эффектов. */
bool coalescing_trace(const Trace &output)
{
    const char *expected[] = {"0", "false", "", "called", "42", "called", "42",
        "called", "42", "7", "6", "1", "null", "8", "9", "23", "0", "2", "called", "2"};
    if (output.lines.size() != sizeof(expected) / sizeof(*expected))
    {
        std::fprintf(stderr, "Nullish trace size %lu\n", static_cast<unsigned long>(output.lines.size()));
        return false;
    }
    for (size_t i = 0; i < output.lines.size(); ++i)
    {
        if (output.lines[i] != expected[i])
        {
            std::fprintf(stderr, "Nullish trace %lu got %s\n", static_cast<unsigned long>(i), output.lines[i].c_str());
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Test the same ABC 46.16 payload under a synthetic AIR header.
 * This only changes a private fixture copy, never the compiler's target range.
 * RU: Проверить те же ABC 46.16 с тестовым заголовком AIR. Изменить только
 * локальную копию примера, сохраняя диапазон версий компилятора. */
bool air_expression(FVM_Runtime *runtime, FVM_ExecutionMode mode, Bytes image, FVM_AIRProfile profile)
{
    image[3] = profile == FVM_AIR_50 ? 50 : 51;
    FVM_Context *context = 0;
    Trace output;
    output.image = &image;
    output.root = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_air_load_memory(context, profile, &image[0], image.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &output.root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, avm2_test::trace, &output, 0) == FVM_OK &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_OK &&
        coalescing_trace(output) && fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
    fvm_context_destroy(context);
    return ok;
}


/* EN: Ensure error leaves the previous root and metadata intact.
 * RU: Убедиться, что при ошибке прежние корень и метаданные сохранены. */
bool reject(FVM_Context *context, FVM_Object *root, const FVM_SWFInfo &expected,
    const Bytes &film, FVM_Result error)
{
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    FVM_Object *actual = 0;
    return !film.empty() && fvm_swf_inspect(&film[0], film.size(), &info) == error &&
        fvm_load_memory(context, &film[0], film.size()) == error &&
        fvm_swf_info(context, &info) == FVM_OK && same_info(info, expected) &&
        fvm_swf_root(context, &actual) == FVM_OK && actual == root;
}
}

/* EN: Execute all encoded variants and check transactional load failures.
 * RU: Выполнить варианты формата и проверить транзакционный отказ загрузки. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77; /* Independent compiler unavailable / Компилятор недоступен. */
    }
    bool scene = false;
    bool coco = false;
    bool coalescing = false;
    while (argc > 1)
    {
        if (!scene && !std::strcmp(argv[1], "--scene"))
        {
            scene = true;
        }
        else if (!coalescing && !std::strcmp(argv[1], "--coalescing"))
        {
            coalescing = true;
        }
        else if (!coco && !std::strcmp(argv[1], "--coco"))
        {
            coco = true;
        }
        else
        {
            break;
        }
        --argc;
        ++argv;
    }
    const int valid = argc > 3 ? std::atoi(argv[1]) : 0;
    const int invalid = argc > 3 ? std::atoi(argv[2]) : 0;
    if (valid < 3 || invalid < 1 || argc != valid + invalid + 5)
    {
        return EXIT_FAILURE;
    }
    const Bytes fws = read_file(argv[3]);
    FVM_SWFInfo reference;
    reference.struct_size = sizeof(reference);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fws.empty() || fvm_swf_inspect(&fws[0], fws.size(), &reference) != FVM_OK ||
        (reference.version < 13 || reference.version > 43) || reference.declared_length != fws.size() ||
        reference.frame_count != (scene ? 2U : 1U) ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool ok = true;
    for (size_t engine = 0; engine < sizeof(modes) / sizeof(*modes); ++engine)
    {
        for (int i = 0; i < valid; ++i)
        {
            FVM_Context *context = 0;
            const Bytes film = read_file(argv[3 + i]);
            Trace trace;
            FVM_ExecutionStats stats;
            stats.struct_size = sizeof(stats);
            FVM_SWFInfo info;
            info.struct_size = sizeof(info);
            FVM_SWFStageBounds bounds;
            bounds.struct_size = sizeof(bounds);
            const FVM_Result inspect = film.empty() ? FVM_INVALID_ARGUMENT :
                fvm_swf_inspect(&film[0], film.size(), &info);
            const bool ready = inspect == FVM_OK && same_info(info, reference) &&
                fvm_context_create(runtime, &context) == FVM_OK &&
                fvm_execution_set_mode(context, modes[engine], 0) == FVM_OK &&
                fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
            const FVM_Result played = ready ? first_frame(film, trace, context) : FVM_ERROR;
            FVM_MovieClipPlaybackInfo playback;
            playback.struct_size = sizeof(playback);
            bool pass = ready && played == FVM_OK &&
                (!scene || (fvm_movieclip_advance(context, trace.root, 1) == FVM_OK &&
                    fvm_movieclip_get_playback_info(context, trace.root, &playback) == FVM_OK &&
                    playback.frame == 2 && playback.total_frames == 2 && playback.entered)) &&
                (coalescing ? coalescing_trace(trace) && air_expression(runtime, modes[engine], film, FVM_AIR_50) &&
                    air_expression(runtime, modes[engine], film, FVM_AIR_51) :
                    trace.lines.size() == 1 && trace.lines[0] == (coco ? "42" : "zws 22")) &&
                fvm_swf_stage_bounds(context, &bounds) == FVM_OK &&
                bounds.x_min == 0 && bounds.y_min == 0 &&
                bounds.x_max == (scene ? 20000 : coco ? 12800 : 6400) &&
                bounds.y_max == (scene ? 12000 : coco ? 9600 : 4800) &&
                fvm_gc_collect(context, 0) == FVM_OK &&
                fvm_execution_get_stats(context, &stats) == FVM_OK &&
                (modes[engine] == FVM_EXECUTION_JIT && fvm_jit_available() ?
                    stats.native_entries && !stats.fallbacks :
                    stats.interpreter_entries && !stats.native_entries);
            for (int j = 0; pass && j < invalid + 2; ++j)
            {
                const FVM_Result error = j < invalid ? FVM_INVALID_ARGUMENT :
                    j == invalid ? FVM_OUT_OF_MEMORY : FVM_UNSUPPORTED;
                if (!reject(context, trace.root, reference, read_file(argv[3 + valid + j]), error))
                {
                    std::fprintf(stderr, "Rejected case failed: %s\n", argv[3 + valid + j]);
                    pass = false;
                }
            }
            std::printf("SWF%d format=%c case=%d engine=%d: %s native=%lu\n",
                reference.version, film.empty() ? '?' : film[0], i, modes[engine], pass ? "PASS" : "FAIL",
                static_cast<unsigned long>(pass ? stats.native_entries : 0));
            if (!pass)
            {
                std::fprintf(stderr, "inspect=%d ready=%d play=%d lines=%lu\n",
                    inspect, ready, played, static_cast<unsigned long>(trace.lines.size()));
                for (size_t j = 0; j < trace.lines.size(); ++j)
                {
                    std::fprintf(stderr, "%s\n", trace.lines[j].c_str());
                }
            }
            ok = pass && ok;
            fvm_context_destroy(context);
        }
    }
    fvm_runtime_destroy(runtime);

    /* EN: A limit sufficient for output but not probability table must fail.
     * RU: Бюджет на выход, недостаточный для таблицы вероятностей, даёт ошибку. */
    const Bytes zws = read_file(argv[5]);
    config.memory_limit_bytes = static_cast<unsigned long>(fws.size() + 1);
    FVM_Context *limited = 0;
    runtime = 0;
    const bool bounded = fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &limited) == FVM_OK && !zws.empty() &&
        fvm_load_memory(limited, &zws[0], zws.size()) == FVM_OUT_OF_MEMORY;
    fvm_context_destroy(limited);
    fvm_runtime_destroy(runtime);
    return ok && bounded ? EXIT_SUCCESS : EXIT_FAILURE;
}

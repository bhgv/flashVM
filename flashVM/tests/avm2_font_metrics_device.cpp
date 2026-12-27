/* Copyright (c) 2026 bhgv
 * EN: Check device metric resolution directly and in actual SWF interpreter/JIT.
 * RU: Проверить метрики шрифта хоста напрямую и в реальном SWF/JIT.
 */
#include "avm2_fixture.hpp"
#include "avm2_fte_line_checks.hpp"
#include "avm2_fte_bidi_checks.hpp"
#include "avm2_fte_aligned_tab_checks.hpp"
#include "../src/avm2/font_lookup.h"
#include "../src/avm2/initializer.hpp"
#include "flashvm/standard_text.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/gc.h"
#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
const unsigned char face[] = { /* Original CFF source / Собственный CFF. */
#include "fixtures/avm2/font4/face.inc"
};


/* EN: Register exact host family and style; no platform font is required.
 * RU: Зарегистрировать точное семейство и начертание без системных шрифтов. */
FVM_Result register_face(FVM_Context *context)
{
    FVM_Result status = fvm_standard_text_register_font_variant(context, "FVM Device",
        FVM_TEXT_FONT_BOLD, face, sizeof(face), 0);
    if (status == FVM_OK)
    {
        status = fvm_standard_text_register_font(context, "FVM Device", face, sizeof(face), 0);
    }
    return status;
}


/* [GC:] EN: Verify exact owner, family/style and native metric result contracts.
 * RU: Проверить точного владельца, семейство/начертание и контракт метрик. */
bool direct(FVM_Context *context)
{
    FVM_AVM2Movie movie;
    movie.owner = context;
    FVM_Value name;
    fvm_value_string(&name, "FVM Device");
    FVM_FTEFontMetrics result;
    result.em_size = 314;
    const FVM_Result registered = register_face(context);
#ifdef FVM_HAS_FONTS
    if (registered != FVM_OK ||
        fvm_avm2_font_metrics(context, &movie, &name, FVM_TEXT_FONT_BOLD, 0, 20, &result) != FVM_OK ||
        result.em_size != 20 || result.em_y != -16 ||
        fvm_avm2_font_metrics(context, &movie, &name, FVM_TEXT_FONT_ITALIC, 0, 40, &result) != FVM_NOT_FOUND ||
        result.em_size != 20 ||
        fvm_avm2_font_metrics(context, &movie, &name, FVM_TEXT_FONT_BOLD, 1, 40, &result) != FVM_NOT_FOUND ||
        result.em_size != 20)
    {
        return false;
    }
    fvm_value_string(&name, "fvm device");
    return fvm_avm2_font_metrics(context, &movie, &name, FVM_TEXT_FONT_REGULAR, 0, 40, &result) == FVM_NOT_FOUND &&
        result.em_size == 20 && avm2_fte_line_test::direct(context, movie) &&
        avm2_fte_line_test::aligned_grids(face, sizeof(face));
#else
    return registered == FVM_UNSUPPORTED &&
        fvm_avm2_font_metrics(context, &movie, &name, FVM_TEXT_FONT_BOLD, 0, 20, &result) == FVM_UNSUPPORTED &&
        result.em_size == 314 && avm2_fte_line_test::direct(context, movie);
#endif
}


/* EN: In a fresh context, install host face, execute one SWF frame and verify
 * exact trace and native entry counters. Release all resources before return.
 * RU: В новом контексте установить шрифт, выполнить кадр SWF, проверить точную
 * трассу и входы в машинный код. Освободить ресурсы до возврата. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
    const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    const bool ready = register_face(context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result status = ready ? first_frame(image, output, context) : FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT;
    const bool passed = status == FVM_OK && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? fvm_jit_available() && stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
            !stats.native_entries && stats.interpreter_entries) &&
        (avm2_fte_bidi_test::is_document(output.root) ? avm2_fte_bidi_test::run(context, output.root) :
            avm2_fte_line_test::check(context, output.root));
    if (passed)
    {
        std::printf("Device FontMetrics and FTE line layout mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "Device FontMetrics mode %d failed with %d\n", mode, status);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: With no arguments test the C API; --reference checks the supplied SWF/trace.
 * RU: Без аргументов проверить C API; --reference проверяет переданные SWF/трассу. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool passed = false;
    if (argc == 1)
    {
        FVM_Context *context = 0;
        if (fvm_context_create(runtime, &context) == FVM_OK)
        {
            passed = direct(context);
            fvm_context_destroy(context);
        }
    }
    else if (argc == 5 && !std::strcmp(argv[1], "--reference") && !std::strcmp(argv[4], "1"))
    {
        std::ifstream movie_file(argv[2], std::ios::binary);
        std::ifstream trace_file(argv[3]);
        if (movie_file && trace_file)
        {
            const std::istreambuf_iterator<char> start(movie_file);
            const Bytes image(start, (std::istreambuf_iterator<char>()));
            std::vector<std::string> expected;
            std::string line;
            while (std::getline(trace_file, line))
            {
                expected.push_back(line);
            }
            const bool interpreted = run(runtime, FVM_EXECUTION_INTERPRETER, image, expected);
            const bool compiled = run(runtime, FVM_EXECUTION_JIT, image, expected);
            passed = interpreted && compiled;
        }
    }
    fvm_runtime_destroy(runtime);
    if (!passed)
    {
        std::fprintf(stderr, "Host font lookup contract failed\n");
    }
    return passed ? 0 : 1;
}

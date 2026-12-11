/* Copyright (c) 2026 bhgv
 * EN: Verify native transfer atomicity and real SWF 9 display order across two frames.
 * RU: Проверить согласованность переноса и порядок SWF 9 на двух реальных кадрах.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/raster.h"
#include "../src/core/execution_work_scope.hpp"
#include "../src/standard/movieclip_order.hpp"
#include "../src/standard/movieclip_scene.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
using fvm_scene_order::Order;
const unsigned long TestBudget = 1000000; /* Shared budget with room to force the final staging failure. */


/* EN: Append a little-endian UI16 used by authored SWF tags.
 * RU: Записать UI16 в порядке little-endian для авторского тега SWF. */
void word(Bytes &bytes, unsigned long value)
{
    bytes.push_back(static_cast<unsigned char>(value));
    bytes.push_back(static_cast<unsigned char>(value >> 8));
}


/* EN: Read a little-endian integer from a previously checked span.
 * RU: Прочитать целое little-endian из проверенного участка. */
unsigned long little(const Bytes &bytes, size_t offset, size_t width)
{
    unsigned long value = 0;
    for (size_t i = 0; i < width; ++i)
    {
        value |= static_cast<unsigned long>(bytes[offset + i]) << (8 * i);
    }
    return value;
}


/* EN: Put a named instance of the drawing shell at an authored depth.
 * RU: Поместить именованный экземпляр рисуемого клипа на авторскую глубину. */
void place(Bytes &swf, unsigned int depth, const char *name, unsigned int mask_end)
{
    const unsigned int flags = 0x26U | (mask_end ? 0x40U : 0U); /* Character, matrix, name and optional ClipDepth. */
    Bytes payload(1, static_cast<unsigned char>(flags));
    word(payload, depth);
    word(payload, 7);       /* Empty MovieClip symbol filled by the AS3 constructor. */
    payload.push_back(0);  /* Identity SWF MATRIX. */
    payload.insert(payload.end(), name, name + std::strlen(name) + 1);
    if (mask_end)
    {
        word(payload, mask_end);
    }
    tag(swf, 26, &payload[0], payload.size());
}


/* EN: Add three authored slots and a second-frame move while preserving the original ABC.
 * RU: Добавить три авторских слота и перемещение второго кадра, сохранив исходный ABC. */
Bytes add_timeline(const Bytes &compiled)
{
    if (compiled.size() < 15 || compiled[0] != 'F' || compiled[1] != 'W' || compiled[2] != 'S' || compiled[3] != 9)
    {
        return Bytes();
    }
    const size_t start = 8 + (5 + 4 * (compiled[8] >> 3) + 7) / 8 + 4;
    if (start > compiled.size() || little(compiled, start - 2, 2) != 1)
    {
        return Bytes();
    }
    Bytes swf(compiled.begin(), compiled.begin() + start);
    swf[start - 2] = 2;
    size_t pos = start;
    while (compiled.size() - pos >= 2)
    {
        const size_t first = pos;
        const unsigned long header = little(compiled, pos, 2);
        const unsigned int type = header >> 6;
        unsigned long size = header & 63U;
        pos += 2;
        if (size == 63)
        {
            if (compiled.size() - pos < 4)
            {
                return Bytes();
            }
            size = little(compiled, pos, 4);
            pos += 4;
        }
        if (size > compiled.size() - pos)
        {
            return Bytes();
        }
        if (type == 1)
        {
            const unsigned char shell[] = {7, 0, 1, 0, 0x40, 0, 0, 0}; /* DefineSprite, one empty frame. */
            tag(swf, 39, shell, sizeof(shell));
            place(swf, 1, "orderMask", 2);
            place(swf, 2, "orderRed", 0);
            place(swf, 3, "orderBlue", 0);
            tag(swf, 1);
            const unsigned char move[] = {5, 2, 0, 0x10, 0x78, 0x00}; /* Move depth 2 by 60 twips at frame two. */
            tag(swf, 26, move, sizeof(move));
            tag(swf, 1);
            tag(swf, 0);
            for (size_t i = 0; i < 4; ++i)
            {
                swf[4 + i] = static_cast<unsigned char>(swf.size() >> (8 * i));
            }
            return swf;
        }
        if (!type)
        {
            break;
        }
        swf.insert(swf.end(), compiled.begin() + first, compiled.begin() + pos + size);
        pos += size;
    }
    return Bytes();
}


/* EN: Compare interior and empty pixels from both native display paths.
 * RU: Сверить внутренние и пустые пиксели обоих путей отрисовки. */
bool verify_pixels(FVM_Context *context, FVM_Object *root, bool moved)
{
    const unsigned int width = 48, height = 32;
    unsigned char pixels[width * height * 4] = {0};
    FVM_RasterSurface surface = {pixels, width, height, width * 4};
    const FVM_Result rendered = fvm_movieclip_render(context, root, &surface);
    if (rendered != FVM_OK)
    {
        std::fprintf(stderr, "Render display-list frame failed with %d\n", rendered);
        return false;
    }
    const unsigned int samples[][6] = {
        {3, 4, moved ? 0U : 255U, 0, moved ? 255U : 0U, 255},
        {6, 4, 255, 0, 0, 255}, {9, 4, 0, 0, 255, 255}, {0, 1, 0, 0, 255, 255},
        {2, 20, 204, 85, 0, 255}, {12, 20, 0, 153, 0, 255}, {19, 20, 102, 0, 204, 255},
        {30, 20, 0, 136, 204, 255}, {38, 20, 0, 0, 0, 0}
    };
    for (size_t i = 0; i < sizeof(samples) / sizeof(*samples); ++i)
    {
        const unsigned int *s = samples[i];
        const unsigned char *p = pixels + 4 * (s[1] * width + s[0]);
        if (p[0] != s[2] || p[1] != s[3] || p[2] != s[4] || p[3] != s[5])
        {
            std::fprintf(stderr, "Frame %d pixel %u,%u got %d,%d,%d,%d\n",
                moved ? 2 : 1, s[0], s[1], p[0], p[1], p[2], p[3]);
            return false;
        }
    }
    return true;
}


/* EN: Force a metered error during staged transfer, then commit the same edit.
 * RU: Исчерпать бюджет при подготовке переноса, затем выполнить тот же перенос. */
bool verify_transfer(FVM_Runtime *runtime)
{
    using namespace fvm_movieclip_storage;
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FVM_Object *left = 0, *right = 0, *first = 0, *second = 0, *left_table = 0, *right_table = 0;
    FVM_ExecutionWorkScope free(context, false);
    Order left_order, right_order;
    const bool ready = fvm_standard_install(context) == FVM_OK &&
        fvm_movieclip_create(context, "left", 1, &left) == FVM_OK && fvm_gc_pin(context, left) == FVM_OK &&
        fvm_movieclip_create(context, "right", 1, &right) == FVM_OK && fvm_gc_pin(context, right) == FVM_OK &&
        fvm_movieclip_create(context, "first", 1, &first) == FVM_OK && fvm_gc_pin(context, first) == FVM_OK &&
        fvm_movieclip_create(context, "second", 1, &second) == FVM_OK && fvm_gc_pin(context, second) == FVM_OK &&
        fvm_movieclip_scene_children(left, &left_table) == FVM_OK &&
        fvm_movieclip_scene_children(right, &right_table) == FVM_OK &&
        fvm_scene_order::attach(*left, *left_table, *first, left_order, 0, free) == FVM_OK &&
        fvm_scene_order::attach(*right, *right_table, *second, right_order, 0, free) == FVM_OK;
    bool passed = false;
    if (ready)
    {
        FVM_ExecutionWorkScope limited(context);
        context->avm1_steps = TestBudget - 3;
        Order attempt = right_order;
        passed = fvm_scene_order::attach(*right, *right_table, *first, attempt, 0, limited) == FVM_ERROR &&
            parent(first) == left && parent(second) == right &&
            left_table->indexed.size() == 1 && right_table->indexed.size() == 1 &&
            fvm_scene_order::attach(*right, *right_table, *first, right_order, 0, free) == FVM_OK &&
            fvm_gc_collect(context, 0) == FVM_OK && parent(first) == right && parent(second) == right &&
            left_table->indexed.empty() && right_table->indexed.size() == 2;
    }
    if (!passed)
    {
        std::fprintf(stderr, "Staged display-list transfer check failed\n");
    }
    fvm_context_destroy(context);
    return passed;
}


/* EN: Compare AS3 results, actual machine-code entries and each authored frame.
 * RU: Сверить результаты AS3, входы в машинный код и оба авторских кадра. */
bool verify_movie(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    const char *const lines[] = {"authored true true true", "insert true true", "reorder 2 true 1 true true",
        "bounds 2006 true 4 0", "foreign 2025", "cycle 2024 true", "loader 2069 true",
        "transfer 2 true true true true true 1 1", "final 3 true true true true true"};
    const std::vector<std::string> expected(lines, lines + sizeof(lines) / sizeof(lines[0]));
    Trace trace;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result result = ready ? first_frame(image, trace, context) : FVM_ERROR;
    const bool passed = result == FVM_OK && trace.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries) &&
        fvm_gc_collect(context, 0) == FVM_OK && verify_pixels(context, trace.root, false) &&
        fvm_movieclip_advance(context, trace.root, 1) == FVM_OK && trace.lines == expected &&
        verify_pixels(context, trace.root, true);
    if (passed)
    {
        std::printf("AVM2 display order mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 display order mode %d failed with %d\n", mode, result);
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Verify staging with no inputs, then test each externally compiled movie in both modes.
 * RU: Проверить подготовку переноса и запустить переданные фильмы в обоих режимах. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    config.instruction_limit = TestBudget;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = verify_transfer(runtime);
    for (int file = 1; file < argc && passed; ++file)
    {
        std::ifstream input(argv[file], std::ios::binary);
        const std::istreambuf_iterator<char> start(input);
        const Bytes compiled(start, (std::istreambuf_iterator<char>()));
        const Bytes movie = add_timeline(compiled);
        passed = verify_movie(runtime, FVM_EXECUTION_INTERPRETER, movie) &&
            verify_movie(runtime, FVM_EXECUTION_JIT, movie);
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

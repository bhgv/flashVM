/* Copyright (c) 2026 bhgv
 * EN: Compare AS3 bitmap traces and rendered pixels in the interpreter and JIT.
 * RU: Сравнить вывод и пиксели Bitmap AS3 в интерпретаторе и JIT.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/raster.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const char *const Expected[] = {
    "rect|4|3|true", "alpha|true", "copy|true", "threshold|0|0|2|1|2|true", "merge|true", "noise|true",
    "pixelBytes|true|true|true", "pixelEof|2030|5|true",
    "compareSize|0|0|-3|-4", "comparePixels|true|true|true|true|true", "compareNull|2007", "compareDisposed|2015",
    "hitPoint|true|true|true|true", "hitBox|true|true|true|true", "hitBitmap|true|true|true",
    "hitKind|2005", "hitDisposed|true",
    "colorConcat|true", "colorPacked|true", "colorRegion|true", "colorAlpha|true",
    "draw|true", "disposed|2015",
    "view|true|never|5|7|1|4|4", "hit|true|false", "changed", "replaced|true"
}; /* Expected typed values and synchronous display edits. */


const char *const FilterTrace[] = {
    "copies|true|true|true", "pixel|true|true", "families|true|true|true", "shade|true|true", "kernel|true",
    "reset|true|true", "preference|true|true"
}; /* Expected typed returns, detached values and explicit cache preferences. */


/* EN: Report exact rendered RGBA on mismatch against the expected ARGB word.
 * RU: При несовпадении показать точные RGBA относительно ожидаемого ARGB. */
bool sample(const unsigned char *pixels, unsigned width, unsigned x, unsigned y, unsigned long argb)
{
    const unsigned char *p = pixels + 4 * (y * width + x);
    const unsigned long actual = (static_cast<unsigned long>(p[3]) << 24) | (static_cast<unsigned long>(p[0]) << 16) |
        (static_cast<unsigned long>(p[1]) << 8) | p[2];
    if (actual != argb)
    {
        std::fprintf(stderr, "Pixel %u,%u got %08lx (wanted %08lx)\n", x, y, actual, argb);
    }
    return actual == argb;
}


/* EN: Check both render paths before and after modifying and replacing the source.
 * RU: Сравнить два варианта отрисовки до и после изменения и смены источника. */
bool render(FVM_Context *context, FVM_Object *root, unsigned int frame, bool filters)
{
    const unsigned int width = 24, height = 16;
    unsigned char pixels[4 * width * height] = {};
    FVM_RasterSurface surface;
    surface.pixels = pixels;
    surface.width = width;
    surface.height = height;
    surface.stride = 4 * width;
    const FVM_Result result = fvm_movieclip_render(context, root, &surface);
    if (result != FVM_OK)
    {
        std::fprintf(stderr, "Bitmap render failed with %d\n", result);
        return false;
    }
    if (filters)
    {
        return sample(pixels, width, 6, 6, frame == 1 ? 0xff005522UL : 0xff225566UL);
    }
    const unsigned long shared = frame == 1 ? 0xff112233UL : 0xffee5566UL;
    return sample(pixels, width, 4, 6, frame == 3 ? 0xff0000ffUL : shared) &&
        sample(pixels, width, 12, 4, shared) &&
        sample(pixels, width, 7, 8, frame == 3 ? 0UL : 0xff112233UL);
}


/* EN: Run a three-tick scene with collection between ticks and native-entry verification.
 * RU: Выполнить три тика со сборкой мусора между ними и проверкой машинных входов. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, bool filters)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_Result status = fvm_execution_set_mode(context, mode, 0);
    if (status == FVM_OK)
    {
        status = fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED);
    }
    if (status == FVM_OK)
    {
        status = first_frame(image, output, context);
    }
    bool painted = status == FVM_OK && render(context, output.root, 1, filters);
    for (unsigned int frame = 2; painted && frame <= 3; ++frame)
    {
        status = fvm_gc_collect(context, 0);
        if (status == FVM_OK)
        {
            status = fvm_movieclip_advance(context, output.root, 1);
        }
        painted = status == FVM_OK && render(context, output.root, frame, filters);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const char *const *expected = filters ? FilterTrace : Expected;
    const size_t count = filters ? sizeof(FilterTrace) / sizeof(*FilterTrace) : sizeof(Expected) / sizeof(*Expected);
    const bool passed = painted && output.lines == std::vector<std::string>(expected, expected + count) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (passed)
    {
        std::printf("AVM2 %s mode %d on %s, %lu native entries\n", filters ? "filters" : "bitmaps", mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 %s mode %d failed with %d\n", filters ? "filters" : "bitmaps", mode, status);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Check each source-built movie in both execution modes.
 * RU: Проверить каждый фильм из исходников в обоих режимах. */
int main(int argc, char **argv)
{
    if (argc < 2)
    {
        return 77;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = true;
    bool filters = false;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--filters") == 0)
        {
            filters = true;
            continue;
        }
        std::ifstream input(argv[i], std::ios::binary);
        const Bytes bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        passed = verify(runtime, FVM_EXECUTION_INTERPRETER, bytes, filters) && passed;
        passed = verify(runtime, FVM_EXECUTION_JIT, bytes, filters) && passed;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

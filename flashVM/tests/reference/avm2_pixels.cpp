/* Copyright (c) 2026 bhgv
 * EN: Compare complete SWF 9 reference frames against independent RGBA PNGs.
 * RU: Сравнивать целые эталонные кадры SWF 9 с независимыми PNG RGBA.
 */
#include "../avm2_fixture.hpp"
#include "../../src/capi/swf_image_internal.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/stage.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const unsigned int SWF9Version = 9; /* Only SWF 9 results count in this reference suite. */
const unsigned int RgbaBytes = 4;   /* One byte per RGB and alpha channel. */
const unsigned int ColorMax = 255;  /* Full intensity or opaque alpha. */


/* EN: Read all bytes from path. A missing or unreadable file yields an empty vector.
 * RU: Прочитать все байты path. Отсутствующий или нечитаемый файл даёт пустой вектор. */
Bytes read_file(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}


/* EN: Compare all channels of the tightly packed buffers for width by height pixels.
 * Report the first failing coordinate, its values and the total mismatch count.
 * RU: Сравнить все каналы буферов из width на height пикселей без промежутков.
 * Показать координату и компоненты первого несовпадения и их общее число. */
bool matches(const Bytes &actual, const unsigned char *reference,
             unsigned int width, unsigned int height, int tolerance)
{
    size_t differences = 0;
    for (size_t i = 0; i < actual.size(); i += RgbaBytes)
    {
        bool different = false;
        for (size_t channel = 0; channel < RgbaBytes; ++channel)
        {
            if (std::abs(static_cast<int>(actual[i + channel]) - reference[i + channel]) > tolerance)
            {
                different = true;
                break;
            }
        }
        if (!different)
        {
            continue;
        }
        if (!differences)
        {
            std::fprintf(stderr, "Pixel %u,%u: %u,%u,%u,%u expected %u,%u,%u,%u (tolerance %d)\n",
                static_cast<unsigned int>(i / RgbaBytes % width), static_cast<unsigned int>(i / RgbaBytes / width),
                actual[i], actual[i + 1], actual[i + 2], actual[i + 3],
                reference[i], reference[i + 1], reference[i + 2], reference[i + 3], tolerance);
        }
        ++differences;
    }
    if (differences)
    {
        std::fprintf(stderr, "%lu of %lu pixels differ\n",
            static_cast<unsigned long>(differences), static_cast<unsigned long>(width) * height);
    }
    return !differences;
}


/* EN: Paint one already constructed frame at its authored extent and origin.
 * context owns root. Reference and actual share the decoded pixel dimensions.
 * RU: Нарисовать построенный кадр в авторских координатах без масштабирования.
 * context владеет root. Размер результата совпадает с декодированным эталоном. */
FVM_Result render(FVM_Context *context, FVM_Object *root, unsigned int width, unsigned int height, Bytes &actual)
{
    FVM_SWFStageBounds bounds = {sizeof(bounds), 0, 0, 0, 0};
    FVM_Result status = fvm_swf_stage_bounds(context, &bounds);
    if (status != FVM_OK)
    {
        return status;
    }
    if (bounds.x_min || bounds.y_min ||
        bounds.x_max != static_cast<long>(width) * FVM_SWF_TWIPS_PER_PIXEL ||
        bounds.y_max != static_cast<long>(height) * FVM_SWF_TWIPS_PER_PIXEL)
    {
        std::fprintf(stderr, "Expected authored stage 0,0 to %u,%u px, got %ld,%ld to %ld,%ld twips\n",
            width, height, bounds.x_min, bounds.y_min, bounds.x_max, bounds.y_max);
        return FVM_INVALID_ARGUMENT;
    }
    FVM_RasterColor color = {ColorMax, ColorMax, ColorMax, ColorMax};
    status = fvm_stage_get_background(context, &color);
    if (status != FVM_OK && status != FVM_NOT_FOUND)
    {
        return status;
    }
    actual.resize(static_cast<size_t>(width) * height * RgbaBytes);
    for (size_t i = 0; i < actual.size(); i += RgbaBytes)
    {
        actual[i] = color.r;
        actual[i + 1] = color.g;
        actual[i + 2] = color.b;
        actual[i + 3] = color.a;
    }
    FVM_RasterSurface surface = {&actual[0], width, height, static_cast<size_t>(width) * RgbaBytes};
    return fvm_movieclip_render(context, root, &surface);
}


/* EN: Load the movie into a fresh mode-specific context. Compare one complete
 * frame with the external PNG and require JIT entries without fallback when available.
 * RU: Загрузить фильм в новый контекст выбранного режима. Сравнить целый кадр
 * с внешним PNG и при наличии JIT требовать нативных входов без отката. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
            const unsigned char *reference, unsigned int width, unsigned int height, int tolerance)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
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
        status = fvm_stage_set_quality(context, FVM_STAGE_QUALITY_LOW);
    }
    if (status == FVM_OK)
    {
        status = first_frame(image, output, context);
    }
    Bytes actual;
    if (status == FVM_OK)
    {
        status = render(context, output.root, width, height, actual);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = status == FVM_OK && matches(actual, reference, width, height, tolerance) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (passed)
    {
        std::printf("SWF 9 mode %d on %s: %u x %u RGBA, tolerance %d, %lu native entries\n",
            mode, fvm_jit_backend_name(), width, height, tolerance, stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "SWF 9 pixel reference failed in mode %d, status %d\n", mode, status);
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Compare a SWF 9 movie and the expected PNG in both engines within a
 * given per-channel tolerance. The PNG decoder returns a malloc-owned buffer.
 * RU: Сравнить фильм SWF 9 и ожидаемый PNG в обоих движках с заданным
 * допуском на канал. Декодер PNG возвращает буфер, выделенный malloc. */
int main(int argc, char **argv)
{
    if (argc != 4)
    {
        std::fprintf(stderr, "Usage: flashvm_test_avm2_pixels MOVIE EXPECTED.png TOLERANCE\n");
        return EXIT_FAILURE;
    }
    char *end = 0;
    const long tolerance = std::strtol(argv[3], &end, 10);
    const Bytes image = read_file(argv[1]);
    const Bytes png = read_file(argv[2]);
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    if (end == argv[3] || *end || tolerance < 0 || tolerance >= ColorMax || image.empty() || png.empty() ||
        fvm_swf_inspect(&image[0], image.size(), &info) != FVM_OK || info.version != SWF9Version)
    {
        std::fprintf(stderr, "Expected a SWF 9, a PNG and a valid tolerance\n");
        return EXIT_FAILURE;
    }
    unsigned char *reference = 0;
    unsigned int width = 0, height = 0;
    if (fvm_swf_decode_png(&png[0], png.size(), FVM_SWF_DEFAULT_LIMIT, &width, &height, &reference) != FVM_OK)
    {
        std::fprintf(stderr, "Could not decode %s\n", argv[2]);
        return EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    bool passed = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK;
    if (passed)
    {
        const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image, reference, width, height, tolerance);
        const bool compiled = verify(runtime, FVM_EXECUTION_JIT, image, reference, width, height, tolerance);
        passed = interpreted && compiled;
        fvm_runtime_destroy(runtime);
    }
    std::free(reference);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

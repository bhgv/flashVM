/* Copyright (c) 2026 bhgv
 * EN: Exercise AVM2 Graphics through raw ABC and optimized or plain SWF 9 movies.
 * RU: Проверить Graphics AVM2 через ABC и фильмы SWF 9 с оптимизацией и без.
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


/* EN: Assemble ABC that constructs a Shape and retrieves its Graphics twice.
 * RU: Собрать ABC для создания Shape и повторного чтения Graphics. */
Bytes graphics_movie()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Shape", "graphics", "flash.display"};
    const size_t count = sizeof(names) / sizeof(*names);
    u30(abc, static_cast<unsigned long>(count + 1));
    for (size_t i = 0; i < count; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, 4, 0};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, 4);
    for (unsigned long i = 1; i < 4; ++i)
    {
        abc.push_back(7); /* QName, packaged only for Shape. */
        abc.push_back(i == 2 ? 2 : 1);
        u30(abc, i);
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char code[] = {
        0xd0, 0x30, 0x60, 2, 0x42, 0, 0xd5,      /* var shape = new Shape(); */
        0x5d, 1, 0xd1, 0x66, 3, 0xd1, 0x66, 3,  /* trace(shape.graphics === shape.graphics); */
        0xac, 0x4f, 1, 1, 0x47
    };
    body(abc, 0, 3, 2, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}


/* EN: Compare gradient sample phases and color-space behavior using interior pixels.
 * RU: Сверить фазы градиентов и цветовое пространство по внутренним пикселям. */
bool verify_gradients(const unsigned char *pixels, unsigned int width)
{
    const unsigned char *rgb = pixels + 4 * (54 * width + 13);
    const unsigned char *reflect_a = pixels + 4 * (54 * width + 32);
    const unsigned char *reflect_b = pixels + 4 * (54 * width + 35);
    const unsigned char *radial_near = pixels + 4 * (55 * width + 66);
    const unsigned char *radial_far = pixels + 4 * (55 * width + 57);
    const unsigned char *repeat_a = pixels + 4 * (69 * width + 7);
    const unsigned char *repeat_b = pixels + 4 * (69 * width + 15);
    const unsigned char *repeat_light = pixels + 4 * (69 * width + 13);
    const unsigned char *linear = pixels + 4 * (84 * width + 11);
    const bool rgb_mix = std::abs(static_cast<int>(rgb[0]) - 135) <= 4 && rgb[1] == 0 &&
        std::abs(static_cast<int>(rgb[2]) - 120) <= 4 && rgb[3] == 255;
    const bool reflected = std::abs(static_cast<int>(reflect_a[0]) - static_cast<int>(reflect_b[0])) <= 2 &&
        reflect_a[0] >= 40 && reflect_a[0] <= 55 && reflect_a[3] == 255 && reflect_b[3] == 255;
    const bool focal = radial_near[0] > radial_far[0] + 20 &&
        radial_near[1] == 255 && radial_far[1] == 255 && radial_near[3] == 255 && radial_far[3] == 255;
    const bool repeat = std::abs(static_cast<int>(repeat_a[0]) - static_cast<int>(repeat_b[0])) <= 2 &&
        repeat_a[0] >= 40 && repeat_a[0] <= 55 && repeat_light[0] > 220 &&
        repeat_a[3] == 255 && repeat_b[3] == 255 && repeat_light[3] == 255;
    const bool linear_light = std::abs(static_cast<int>(linear[0]) - 182) <= 5 &&
        linear[0] == linear[1] && linear[1] == linear[2] && linear[3] == 255;
    if (!(rgb_mix && reflected && focal && repeat && linear_light))
    {
        std::fprintf(stderr, "Gradient samples: RGB %d,%d,%d,%d reflect %d/%d focal %d/%d repeat %d/%d/%d linear %d\n",
            rgb[0], rgb[1], rgb[2], rgb[3], reflect_a[0], reflect_b[0], radial_near[0], radial_far[0],
            repeat_a[0], repeat_b[0], repeat_light[0], linear[0]);
        return false;
    }
    return true;
}


/* EN: Compare interior and empty pixels from the shared renderer against an independent oracle.
 * RU: Сверить внутренние и пустые пиксели общего растеризатора с эталоном. */
bool verify_pixels(FVM_Context *context, FVM_Object *root)
{
    const unsigned int width = 80, height = 92;
    unsigned char pixels[width * height * 4] = {0};
    FVM_RasterSurface surface = {pixels, width, height, width * 4};
    const FVM_Result rendered = fvm_movieclip_render(context, root, &surface);
    if (rendered != FVM_OK)
    {
        std::fprintf(stderr, "Native render failed with %d\n", rendered);
        return false;
    }
    const unsigned int samples[][6] = {
        {3, 3, 170, 0, 0, 255}, {9, 8, 0, 0, 204, 255},
        {32, 10, 0, 153, 0, 255}, {48, 9, 204, 119, 0, 255},
        {40, 2, 0, 0, 0, 0}, {26, 4, 0, 0, 0, 0},
        {5, 33, 0, 0, 0, 0}, {28, 32, 0, 0, 0, 0},
        {47, 33, 0, 204, 204, 128}, {16, 42, 102, 0, 102, 255},
        {28, 43, 0, 0, 0, 0}, {57, 27, 0, 0, 0, 0},
        {3, 54, 255, 0, 0, 255}, {24, 54, 0, 0, 255, 255},
        {35, 69, 0, 0, 0, 0}, {30, 84, 136, 170, 51, 255}
    };
    for (size_t i = 0; i < sizeof(samples) / sizeof(*samples); ++i)
    {
        const unsigned int *s = samples[i];
        const unsigned char *p = pixels + 4 * (s[1] * width + s[0]);
        /* AGG rounds partial straight-alpha components by one byte. */
        const int rounding = s[5] == 128 ? 1 : 0;
        if (std::abs(static_cast<int>(p[0]) - static_cast<int>(s[2])) > rounding ||
            std::abs(static_cast<int>(p[1]) - static_cast<int>(s[3])) > rounding ||
            std::abs(static_cast<int>(p[2]) - static_cast<int>(s[4])) > rounding || p[3] != s[5])
        {
            std::fprintf(stderr, "Pixel %u,%u got %u,%u,%u,%u\n",
                s[0], s[1], static_cast<unsigned int>(p[0]), static_cast<unsigned int>(p[1]),
                static_cast<unsigned int>(p[2]), static_cast<unsigned int>(p[3]));
            return false;
        }
    }
    return verify_gradients(pixels, width);
}


/* EN: Check exact trace, chosen execution mode and post-execution collection.
 * RU: Сверить вывод, выбранный режим и сборку мусора после исполнения. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
            const std::vector<std::string> &expected, bool pixels)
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
        fvm_gc_collect(context, 0) == FVM_OK && (!pixels || verify_pixels(context, trace.root));
    if (passed)
    {
        std::printf("AVM2 Graphics mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 Graphics mode %d failed with %d\n", mode, result);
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
    const char *const lines[] = {
        "types true true true true true true true true",
        "list 2 2 true true true true 1 true true 2 1 12",
        "remove true true 2 true", "styles true true 5", "bounds 2006", "coordinate 2004 12",
        "matrix true true 2 1 0 16 -81 0 -240 3 true", "gradient length 2004", "gradient order 2004",
        "gradient singular 2004", "gradient radial repeat rgb"
    };
    const std::vector<std::string> expected(lines, lines + sizeof(lines) / sizeof(*lines));
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes) && passed; ++i)
    {
        passed = verify(runtime, modes[i], graphics_movie(), std::vector<std::string>(1, "true"), false);
        for (int file = 1; file < argc && passed; ++file)
        {
            std::ifstream input(argv[file], std::ios::binary);
            const std::istreambuf_iterator<char> start(input);
            const Bytes image(start, (std::istreambuf_iterator<char>()));
            passed = verify(runtime, modes[i], image, expected, true);
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

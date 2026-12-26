/* Copyright (c) 2026 bhgv
 * EN: Compare actual projective stroke pixels through direct and detached raster paths.
 * RU: Сверить реальные пиксели перспективных обводок в прямом и независимом растре.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/movieclip.h"
#include "../src/render/movie_raster.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
struct Sample
{
    int x, y;
    unsigned long rgb;
};


/* EN: Independent shrinking width, projected caps, paints, union and near clipping.
 * RU: Независимые пробы толщины, торцов, стилей, объединения и near-отсечения. */
const Sample Samples[] = {
    {40,30,0xff0000}, {40,33,0xff0000}, {64,32,0xff0000}, {64,35,0x112233},
    {20,30,0xff0000}, {16,30,0x112233}, {69,30,0xff0000}, {73,30,0x112233},
    {45,80,0xff0000}, {56,80,0x0000ff}, {20,80,0x112233},
    {120,30,0x00eeee}, {135,30,0xee00ee}, {98,30,0x112233},
    {112,80,0x881119}, {135,80,0x881119},
    // EN: Round reversal extends beyond x=80. / RU: Круглый разворот выступает за x=80.
    {145,80,0x881119}, {148,80,0x112233},
    {260,200,0xff8800}, {290,200,0xff8800}, {245,200,0x112233},
    {220,50,0x112233}, {220,70,0x112233},
    {40,130,0x00ff00}, {64,133,0x00ff00}, {64,138,0x112233}, {74,130,0x112233}
};


bool pixels(const FVM_RasterSurface &surface, const FVM_Affine &view)
{
    for (size_t i = 0; i < sizeof(Samples) / sizeof(*Samples); ++i)
    {
        const Sample &sample = Samples[i];
        const int x = static_cast<int>(view.xx * sample.x + view.xy * sample.y + view.x0);
        const int y = static_cast<int>(view.yx * sample.x + view.yy * sample.y + view.y0);
        if (x < 0 || y < 0 || static_cast<unsigned>(x) >= surface.width ||
            static_cast<unsigned>(y) >= surface.height)
        {
            return false;
        }
        const unsigned char *p = surface.pixels + y * surface.stride + x * 4;
        const unsigned long rgb = (static_cast<unsigned long>(p[0]) << 16) |
            (static_cast<unsigned long>(p[1]) << 8) | p[2];
        if (std::abs(static_cast<int>(p[0]) - static_cast<int>((sample.rgb >> 16) & 255)) > 1 ||
            std::abs(static_cast<int>(p[1]) - static_cast<int>((sample.rgb >> 8) & 255)) > 1 ||
            std::abs(static_cast<int>(p[2]) - static_cast<int>(sample.rgb & 255)) > 1 || p[3] != 255)
        {
            std::fprintf(stderr, "stage (%d,%d), pixel (%d,%d): %06lx/%u expected %06lx/255\n",
                sample.x, sample.y, x, y, rgb, static_cast<unsigned>(p[3]), sample.rgb);
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Render normal Stage with a nonidentity host view and replay
 * the detached recording after GC. Both surfaces use the same pixel oracle.
 * RU: Нарисовать сцену с преобразованием хоста и воспроизвести
 * независимую запись после GC; обе поверхности сверить с эталоном. */
bool render(FVM_Context *context, FVM_Object *root)
{
    const FVM_Affine views[] = {{1, 0, 0, 1, 0, 0}, {1.5, 0, 0, 1.25, 8, 7}};
    const FVM_RasterColor background = {0, 0, 0, 0};
    for (unsigned int i = 0; i < sizeof(views) / sizeof(*views); ++i)
    {
        const unsigned int width = i ? 512 : 320, height = i ? 320 : 240;
        std::vector<unsigned char> direct(width * height * 4, 0), replay(direct.size(), 0);
        FVM_RasterSurface a = {&direct[0], width, height, width * 4};
        FVM_RasterSurface b = {&replay[0], width, height, width * 4};
        FVM_MovieRaster *record = 0;
        const FVM_Result drawn = i ? fvm_movieclip_render_view(context, root, &a, views + i) :
            fvm_movieclip_render(context, root, &a);
        const FVM_Result captured = fvm_movie_raster_capture(context, root, views + i,
            width, height, background, &record);
        const bool ok = drawn == FVM_OK && captured == FVM_OK &&
            fvm_gc_collect(context, 0) == FVM_OK &&
            fvm_movie_raster_draw(record, &b) == FVM_OK &&
            pixels(a, views[i]) && pixels(b, views[i]) && direct == replay;
        fvm_movie_raster_destroy(record);
        if (!ok)
        {
            std::fprintf(stderr, "graphics projective stroke raster view %u: direct=%d capture=%d\n", i, drawn, captured);
            return false;
        }
    }
    return true;
}


bool exercise(FVM_Runtime *runtime, FVM_ExecutionMode mode, const avm2_test::Bytes &image,
              const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    avm2_test::Trace output;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        avm2_test::first_frame(image, output, context) == FVM_OK &&
        output.lines == expected && fvm_gc_collect(context, 0) == FVM_OK;
    if (output.lines != expected)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "trace: %s\n", output.lines[i].c_str());
        }
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool result = ready && render(context, output.root) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (!result)
    {
        std::fprintf(stderr, "graphics projective stroke raster mode %d: ready=%d\n", mode, ready ? 1 : 0);
    }
    else
    {
        std::printf("AVM2 graphics projective stroke raster mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    fvm_context_destroy(context);
    return result;
}

}


/* EN: Same invocation as other independent ASC fixtures.
 * RU: Такой же вызов, как у других независимых ASC fixtures. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    if (argc != 5 || std::strcmp(argv[1], "--reference") || std::strcmp(argv[4], "1"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    std::ifstream trace(argv[3]);
    const avm2_test::Bytes image((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(trace, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (image.empty() || expected.empty() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = exercise(runtime, FVM_EXECUTION_INTERPRETER, image, expected);
    const bool compiled = exercise(runtime, FVM_EXECUTION_JIT, image, expected);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}

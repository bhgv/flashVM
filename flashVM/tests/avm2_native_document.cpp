/* Copyright (c) 2026 bhgv
 * EN: Verify a document class emitted by the Dis IDE compiler in both ABC engines.
 * RU: Проверить класс документа из компилятора Dis IDE в обоих режимах ABC.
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

enum DocumentCase
{
    DefaultDocument,  /* Basic document class. / Обычный класс документа. */
    AuthoredScene,    /* Document with an authored timeline. / Документ с авторскими кадрами. */
    ListenerScene,    /* Timeline with event listeners. / Кадры с обработчиками событий. */
    InheritedScene    /* Timeline with SWC resources. / Кадры с ресурсами SWC. */
};


/* EN: Render into an owned surface and verify code-generated Graphics and,
 * when stamp is set, the sprite placed by the authored SWLP1 timeline.
 * RU: Отрисовать в собственный растр и проверить Graphics, а при stamp
 * также спрайт, размещённый авторским таймлайном SWLP1. */
bool pixels(FVM_Context *context, FVM_Object *root, bool stamp)
{
    const unsigned width = 48, height = 20;
    unsigned char rgba[4 * width * height] = {};
    FVM_RasterSurface surface;
    surface.pixels = rgba;
    surface.width = width;
    surface.height = height;
    surface.stride = 4 * width;
    if (fvm_movieclip_render(context, root, &surface) != FVM_OK)
    {
        return false;
    }
    const unsigned char color[] = {0x20, 0xc0, 0x60, 0xff};
    const unsigned char red[] = {0xff, 0, 0, 0xff};
    const unsigned char *inside = rgba + 4 * (10 * width + 27);
    const unsigned char *outside = rgba + 4 * (10 * width + 20);
    const unsigned char *authored = rgba + 4 * (17 * width + 25);
    return std::memcmp(inside, color, sizeof(color)) == 0 &&
        std::memcmp(outside, color, sizeof(color)) != 0 &&
        (!stamp || std::memcmp(authored, red, sizeof(red)) == 0);
}


/* EN: Read the native playhead. The constructor should seek once and stop there.
 * RU: Прочитать нативную позицию после единственного перехода и остановки. */
bool paused_at(FVM_Context *context, FVM_Object *root, unsigned frames)
{
    FVM_MovieClipPlaybackInfo playback;
    playback.struct_size = sizeof(playback);
    return fvm_movieclip_get_playback_info(context, root, &playback) == FVM_OK &&
        playback.total_frames == frames && playback.frame == frames && !playback.playing;
}


/* EN: Run the supplied SWF in a private context and verify native entries,
 * constructor uniqueness, graphics, GC and documented frame selection.
 * RU: Выполнить SWF в отдельном контексте и сверить машинные входы,
 * единственный запуск конструктора, графику, сборку мусора и переход. */
bool play(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, unsigned frames, DocumentCase movie)
{
    FVM_Context *context = 0;
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    if (image.empty() || fvm_swf_inspect(&image[0], image.size(), &info) != FVM_OK ||
        info.version != 9 || info.frame_count != frames ||
        fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    bool passed = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(image, output, context) == FVM_OK;
    const bool stamp = movie != DefaultDocument && frames == 2;
    if (passed)
    {
        unsigned long navigation = 0, after_tick = 0;
        passed = paused_at(context, output.root, frames) && pixels(context, output.root, stamp) &&
            fvm_movieclip_get_navigation(context, output.root, &navigation) == FVM_OK && navigation == 1 &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_movieclip_advance(context, output.root, 3) == FVM_OK &&
            paused_at(context, output.root, frames) && pixels(context, output.root, stamp) &&
            fvm_movieclip_get_navigation(context, output.root, &after_tick) == FVM_OK && navigation == after_tick;
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    std::vector<std::string> expected(1, "22");
    expected.push_back(frames == 1 ? "1" : "2");
    if (movie == DefaultDocument || movie == AuthoredScene)
    {
        expected.push_back("3");
        expected.push_back("package");
        expected.push_back("class");
        expected.push_back("2");
        expected.push_back("14");
        expected.push_back("21");
        expected.push_back("2");
        expected.push_back("true");
        expected.push_back("stock!");
        expected.push_back("2");
        expected.push_back("null");
        expected.push_back("null");
        expected.push_back("false");
        expected.push_back("undefined");
        expected.push_back("shelf!?");
        expected.push_back("false");
        expected.push_back("17");
        expected.push_back("second");
        expected.push_back("7");
        expected.push_back("8");
    }
    if (frames == 2)
    {
        expected.push_back("53");
        if (movie == ListenerScene)
        {
            expected.push_back("second");
            expected.push_back("second");
        }
    }
    if (movie == ListenerScene)
    {
        expected.push_back("71");
        expected.push_back("multiply");
    }
    passed = passed && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries >= 7 && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries >= 7);
    std::printf("Native AS3 document, mode %d on %s, %u frames: %s\n",
        mode, fvm_jit_backend_name(), frames, passed ? "PASS" : "FAIL");
    if (!passed)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}


/* EN: Activate a Sprite with an implicit constructor in the unnamed package.
 * RU: Запустить Sprite с неявным конструктором в безымянном пакете. */
bool sprite(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(image, output, context) == FVM_OK && output.lines.empty() &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries == 3 && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries == 3);
    std::printf("Native AS3 default Sprite, mode %d on %s: %s\n",
        mode, fvm_jit_backend_name(), passed ? "PASS" : "FAIL");
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Exercise optimized, debug and two-frame variants built outside the tree.
 * RU: Проверить оптимизированный, отладочный и двухкадровый фильмы вне дерева исходников. */
int main(int argc, char **argv)
{
    DocumentCase movie = DefaultDocument;
    if (argc > 1)
    {
        if (!std::strcmp(argv[1], "--listener-scene"))
        {
            movie = ListenerScene;
        }
        else if (!std::strcmp(argv[1], "--inherited-scene"))
        {
            movie = InheritedScene;
        }
        else if (!std::strcmp(argv[1], "--scene"))
        {
            movie = AuthoredScene;
        }
    }
    const int first = movie == DefaultDocument ? 1 : 2;
    if (argc != first + 4)
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = true;
    for (int i = first; i < argc - 1; ++i)
    {
        std::ifstream input(argv[i], std::ios::binary);
        const Bytes bytes(std::istreambuf_iterator<char>(input), (std::istreambuf_iterator<char>()));
        const unsigned frames = i == argc - 2 ? 2 : 1;
        const bool interpreted = play(runtime, FVM_EXECUTION_INTERPRETER, bytes, frames, movie);
        passed = play(runtime, FVM_EXECUTION_JIT, bytes, frames, movie) && interpreted && passed;
    }
    std::ifstream input(argv[argc - 1], std::ios::binary);
    const Bytes bytes(std::istreambuf_iterator<char>(input), (std::istreambuf_iterator<char>()));
    const bool interpreted = sprite(runtime, FVM_EXECUTION_INTERPRETER, bytes);
    passed = sprite(runtime, FVM_EXECUTION_JIT, bytes) && interpreted && passed;
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

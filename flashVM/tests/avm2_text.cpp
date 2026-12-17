/* Copyright (c) 2026 bhgv
 * EN: Compare script-created text and the real native outline painter in both engines.
 * RU: Сравнить скриптовый текст и штатную отрисовку глифов в обоих режимах.
 */
#include "avm2_fixture.hpp"
#include "../src/core/runtime.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/mouse.h"
#include "flashvm/raster.h"
#include "flashvm/standard_text.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const char *const Expected[] = {
    "text|A🙂|3|true|true", "options|true|left|center|right|justify|bold|boldItalic|italic|regular|device|embedded|true",
    "lookup|true|true|true|true", "format|15|2245734|16|center", "scene|true|true|true|52|24",
    "lines|3|4|4|6|1|true|true", "line indices|0|0|1|-1", "paragraphs|0|0|4|6|4|2|2|-1",
    "masked line|4|true", "line range|2006",
    "wrapped lines|true|true|true|true", "line metrics|true|true|true|true", "line hit|2|0|1|0|1|-1|-1",
    "scrolled line|1", "metrics snapshot|true", "metrics range|2006",
    "single-line markup|true|2", "multiline markup|true|2|1"
}; /* Width and height checks use a caller-supplied font. Colors are exact. */

const char *const SelectionExpected[] = {
    "5 0 0 0", "5 1 4 1", "5 1 4 1", "6 2 2 2", "5 1 4 1", "5 3 3 3", "5 5 5 5", "1063", "5 5 5 5",
    "A<>C", "4 3 3 3", "A<>!C", "5 4 4 4", "AC", "2 1 1 1", "preserve false", "preserve true true"
}; /* UTF-16 positions and literal replacement including a surrogate pair. */

const char *const FontExpected[] = {
    "before|0", "font|zSeries|regular|embedded|ASeries|bold",
    "glyphs|true|false|true|false|false", "base|true|true|true|true|true|false",
    "traits|true|true|true|zSeries", "library|2|ASeries|zSeries", "after|2|ASeries|true|true|true"
}; /* Both classes are emitted by Flex from subsets of repository-owned fonts. */


/* EN: Read binary input from path into a caller-owned vector.
 * RU: Прочитать двоичный файл path в вектор вызывающего. */
Bytes read_file(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    return Bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
}


/* EN: Render an unfocused field and require opaque pixels from its retained highlight.
 * RU: Отрисовать поле вне фокуса и проверить непрозрачные пиксели сохранённой подсветки. */
bool inspect_highlight(FVM_Context *context, FVM_Object *root)
{
    const unsigned int width = 60, height = 32;
    unsigned char pixels[4 * width * height] = {};
    FVM_RasterSurface surface = {pixels, width, height, 4 * width};
    if (fvm_movieclip_render(context, root, &surface) != FVM_OK)
    {
        return false;
    }
    for (unsigned int i = 0; i < width * height * 4U; i += 4U)
    {
        if (pixels[i] == 192 && pixels[i + 1U] == 192 && pixels[i + 2U] == 192 && pixels[i + 3U] == 255)
        {
            return true;
        }
    }
    return false;
}


/* EN: Check the transformed background and an actual non-background glyph pixel.
 * RU: Проверить смещённый фон и хотя бы один пиксель глифа другого цвета. */
bool inspect_pixels(FVM_Context *context, FVM_Object *root)
{
    const unsigned int width = 60, height = 32;
    unsigned char pixels[4 * width * height] = {};
    FVM_RasterSurface surface = {pixels, width, height, 4 * width};
    const FVM_Result result = fvm_movieclip_render(context, root, &surface);
    if (result != FVM_OK)
    {
        std::fprintf(stderr, "Text renderer returned %d\n", result);
        return false;
    }
    const unsigned char *paper = pixels + 4 * (4 * width + 3);
    if (paper[0] != 255 || paper[1] != 238 || paper[2] != 221 || paper[3] != 255 || pixels[3])
    {
        return false;
    }
    for (unsigned int y = 6; y < 28; ++y)
    {
        for (unsigned int x = 5; x < 55; ++x)
        {
            const unsigned char *pixel = pixels + 4 * (y * width + x);
            if (pixel[3] == 255 && pixel[0] == 34 && pixel[1] == 68 && pixel[2] == 102)
            {
                return true;
            }
        }
    }
    return false;
}


/* EN: Set the same registered font in each context and verify trace, collection and execution.
 * RU: Зарегистрировать один шрифт в каждом контексте и проверить трассу, GC и исполнение. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &font, const Bytes &image, bool selection,
            const std::vector<std::string> *reference = 0, bool wheel = false)
{
    FVM_Context *context = 0;
    if (font.empty() || image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_Result status = fvm_execution_set_mode(context, mode, 0);
    if (status == FVM_OK)
    {
        status = fvm_standard_text_register_font(context, "swf9-test", &font[0], font.size(), 0);
    }
    if (status == FVM_OK)
    {
        status = first_frame(image, output, context);
    }
    if (status == FVM_OK && wheel)
    {
        status = fvm_input_dispatch_mouse_wheel(context, -2, 8, 8);
        if (status == FVM_OK)
        {
            status = fvm_input_dispatch_mouse_wheel(context, -2, 128, 8);
        }
        if (status == FVM_OK)
        {
            status = fvm_input_dispatch_mouse_wheel(context, 100, 8, 8);
        }
    }
    if (status == FVM_OK)
    {
        status = fvm_gc_collect(context, 0);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const std::vector<std::string> expected = reference ? *reference : selection ?
        std::vector<std::string>(SelectionExpected, SelectionExpected + sizeof(SelectionExpected) / sizeof(*SelectionExpected)) :
        std::vector<std::string>(Expected, Expected + sizeof(Expected) / sizeof(*Expected));
    const bool passed = status == FVM_OK && (reference || (selection ? inspect_highlight(context, output.root) :
        inspect_pixels(context, output.root))) &&
        output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (passed)
    {
        std::printf("AVM2 text mode %d on %s, %lu native entries\n", mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 text mode %d failed with %d\n", mode, status);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}


/* EN: Compare a source-built reference movie to its counted text trace in both engines.
 * RU: Сравнить фильм из исходника с его текстовой трассой в обоих движках. */
bool verify_reference(FVM_Runtime *runtime, const Bytes &font, const char *movie, const char *trace, bool wheel)
{
    const Bytes image = read_file(movie);
    std::ifstream input(trace);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(input, line))
    {
        expected.push_back(line);
    }
    if (!input.eof() || expected.empty())
    {
        return false;
    }
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, font, image, false, &expected, wheel);
    const bool compiled = verify(runtime, FVM_EXECUTION_JIT, font, image, false, &expected, wheel);
    return interpreted && compiled;
}


/* EN: Lend fonts.swf to the Loader from the test's immutable buffer.
 * RU: Предоставить Loader файл fonts.swf из неизменяемого буфера теста. */
FVM_Result read_library(const char *, const char *path, FVM_SWFLibrarySource *source, void *data)
{
    const Bytes &font_movie = *static_cast<const Bytes *>(data);
    if (std::strcmp(path, "fonts.swf") || font_movie.empty())
    {
        return FVM_NOT_FOUND;
    }
    source->location = "/fixture/fonts.swf";
    source->bytes = &font_movie[0];
    source->size = font_movie.size();
    return FVM_OK;
}


/* [GC:] EN: Check isolated registration, collection of the library's domain and retained glyph pixels.
 * RU: Проверить изоляцию регистрации, сборку домена библиотеки и отрисовку удерживаемых глифов. */
bool verify_fonts(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &font, const Bytes &image, Bytes &library)
{
    FVM_Context *context = 0;
    if (font.empty() || image.empty() || library.empty() || fvm_context_create(runtime, &context) != FVM_OK)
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
        status = fvm_standard_text_register_font(context, "swf9-test", &font[0], font.size(), 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_swf_set_library_reader(context, "/fixture/root.swf", read_library, &library);
    }
    if (status == FVM_OK)
    {
        status = first_frame(image, output, context);
    }
    for (unsigned int tick = 0; status == FVM_OK && tick < 3; ++tick)
    {
        status = fvm_gc_collect(context, 0);
        if (status == FVM_OK)
        {
            status = fvm_movieclip_advance(context, output.root, 1);
        }
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = status == FVM_OK && context->avm2_domains == 1 && inspect_pixels(context, output.root) &&
        output.lines == std::vector<std::string>(FontExpected, FontExpected + sizeof(FontExpected) / sizeof(*FontExpected)) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    std::printf("AVM2 embedded fonts mode %d on %s: %s (%d, %lu domains)\n", mode,
        fvm_jit_backend_name(), passed ? "PASS" : "FAIL", status, static_cast<unsigned long>(context->avm2_domains));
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
}


/* EN: Run each source-built SWF using the font at argv[1], with no generated assets required in Git.
 * RU: Прогнать каждый SWF из исходника со шрифтом argv[1], без готовых ресурсов в Git. */
int main(int argc, char **argv)
{
    if (argc < 3)
    {
        return 77;
    }
    const bool registered = !std::strcmp(argv[1], "--registered-fonts");
    const bool selection = !std::strcmp(argv[1], "--selection");
    const bool wheel = !std::strcmp(argv[1], "--wheel");
    const bool reference = wheel || !std::strcmp(argv[1], "--reference");
    if (reference && argc != 5)
    {
        std::fprintf(stderr, "Usage: --reference|--wheel HOST_FONT MOVIE TRACE\n");
        return EXIT_FAILURE;
    }
    if (registered && (argc < 5 || argc % 2 == 0))
    {
        std::fprintf(stderr, "Usage: --registered-fonts HOST_FONT MOVIE LIBRARY [MOVIE LIBRARY ...]\n");
        return EXIT_FAILURE;
    }
    if (selection && argc < 4)
    {
        std::fprintf(stderr, "Usage: --selection HOST_FONT MOVIE [MOVIE ...]\n");
        return EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const int font_path = registered || selection || reference ? 2 : 1;
    const Bytes font = read_file(argv[font_path]);
    if (reference)
    {
        const bool passed = verify_reference(runtime, font, argv[3], argv[4], wheel);
        fvm_runtime_destroy(runtime);
        return passed ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    bool passed = true;
    for (int i = font_path + 1; i < argc; i += registered ? 2 : 1)
    {
        const Bytes movie = read_file(argv[i]);
        if (registered)
        {
            Bytes library = read_file(argv[i + 1]);
            passed = verify_fonts(runtime, FVM_EXECUTION_INTERPRETER, font, movie, library) && passed;
            passed = verify_fonts(runtime, FVM_EXECUTION_JIT, font, movie, library) && passed;
        }
        else
        {
            passed = verify(runtime, FVM_EXECUTION_INTERPRETER, font, movie, selection) && passed;
            passed = verify(runtime, FVM_EXECUTION_JIT, font, movie, selection) && passed;
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

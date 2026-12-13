/* Copyright (c) 2026 bhgv
 * EN: Compare script-created text and the real native outline painter in both engines.
 * RU: Сравнить скриптовый текст и штатную отрисовку глифов в обоих режимах.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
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
    "lookup|true|true|true|true", "format|15|2245734|16|center", "scene|true|true|true|52|24"
}; /* Width and height checks use a caller-supplied font. Colors are exact. */


/* EN: Read binary input from path into a caller-owned vector.
 * RU: Прочитать двоичный файл path в вектор вызывающего. */
Bytes read_file(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    return Bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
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
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &font, const Bytes &image)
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
    if (status == FVM_OK)
    {
        status = fvm_gc_collect(context, 0);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = status == FVM_OK && inspect_pixels(context, output.root) &&
        output.lines == std::vector<std::string>(Expected, Expected + sizeof(Expected) / sizeof(*Expected)) &&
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
}


/* EN: Run each source-built SWF using the font at argv[1], with no generated assets required in Git.
 * RU: Прогнать каждый SWF из исходника со шрифтом argv[1], без готовых ресурсов в Git. */
int main(int argc, char **argv)
{
    if (argc < 3)
    {
        return 77;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const Bytes font = read_file(argv[1]);
    bool passed = true;
    for (int i = 2; i < argc; ++i)
    {
        const Bytes movie = read_file(argv[i]);
        passed = verify(runtime, FVM_EXECUTION_INTERPRETER, font, movie) && passed;
        passed = verify(runtime, FVM_EXECUTION_JIT, font, movie) && passed;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

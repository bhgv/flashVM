/* Copyright (c) 2026 bhgv
 * EN: Check the published BitmapData of independent SWF 9 loads through both VFS paths.
 * RU: Проверить опубликованный BitmapData независимого SWF 9 для обоих путей VFS.
 */
#include "../avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
const size_t ChunkLength = 128; /* Split each encoded fixture across native read turns. */
const unsigned MaxTicks = 32; /* Bound the sequence of three consecutive loads. */


/* EN: Own one immutable image over all opens and reads within a test.
 * RU: Владеть одним неизменяемым изображением на протяжении всех чтений теста. */
struct Image
{
    const char *name; /* Exact relative URL in the reference SWF. */
    Bytes bytes;     /* Root-owned encoded payload. */
};

typedef std::vector<Image> Images; /* All images available to the isolated test provider. */


/* EN: Read a fixture file in binary mode. An absent file yields an empty vector.
 * RU: Прочитать файл проверки в двоичном режиме. Отсутствующий файл даёт пустой буфер. */
Bytes read(const std::string &path)
{
    std::ifstream input(path.c_str(), std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    return input ? Bytes(start, std::istreambuf_iterator<char>()) : Bytes();
}


/* EN: Resolve an explicitly mounted fixture name from the borrowed image table.
 * RU: Найти явно подключённое имя в заимствованной таблице изображений. */
Image *find_image(void *state, const char *name)
{
    Images &images = *static_cast<Images *>(state);
    for (size_t i = 0; i < images.size(); ++i)
    {
        if (!std::strcmp(name, images[i].name))
        {
            return &images[i];
        }
    }
    return 0;
}


/* EN: Borrow one complete encoded image until the VM finishes the request.
 * RU: Выдать заимствованный буфер изображения до завершения запроса VM. */
FVM_Result buffer_image(const char *, const char *path, FVM_SWFLibrarySource *source, void *state)
{
    const Image *image = find_image(state, path);
    if (!image)
    {
        return FVM_NOT_FOUND;
    }
    source->location = image->name;
    source->bytes = &image->bytes[0];
    source->size = image->bytes.size();
    return FVM_OK;
}


/* EN: Copy a bounded chunk from the borrowed image at the requested offset.
 * RU: Скопировать ограниченную порцию заимствованного изображения с заданного смещения. */
FVM_Result image_chunk(void *state, size_t offset, void *output, size_t capacity, size_t *used)
{
    const Image &image = *static_cast<const Image *>(state);
    if (offset >= image.bytes.size() || !capacity)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *used = std::min(ChunkLength, std::min(capacity, image.bytes.size() - offset));
    std::memcpy(output, &image.bytes[offset], *used);
    return FVM_OK;
}


/* EN: Open the mounted image as a read-only stream with a counted length.
 * RU: Открыть подключённое изображение как поток для чтения с известной длиной. */
FVM_Result stream_image(const char *, const char *path, FVM_SWFLibraryStream *source, void *state)
{
    Image *image = find_image(state, path);
    if (!image)
    {
        return FVM_NOT_FOUND;
    }
    source->location = image->name;
    source->size = image->bytes.size();
    source->read = image_chunk;
    source->state = image;
    return FVM_OK;
}


/* [GC:] EN: Run the fixture with the selected provider and VM mode. Keep image bytes
 * and the trace alive until the context and its pending loads have been destroyed.
 * RU: Выполнить фильм с выбранными поставщиком и режимом VM. Удерживать байты
 * и трассу до освобождения контекста и его незавершённых запросов. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &movie,
            Images &images, const std::vector<std::string> &expected, bool stream)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = stream ? fvm_swf_set_library_stream_reader(context, stream_image, &images) :
            fvm_swf_set_library_reader(context, "/", buffer_image, &images);
    }
    if (result == FVM_OK)
    {
        result = first_frame(movie, output, context);
    }
    for (unsigned tick = 1; result == FVM_OK && tick < MaxTicks && output.lines.size() < expected.size(); ++tick)
    {
        result = fvm_movieclip_advance(context, output.root, 1);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  stats.interpreter_entries && !stats.native_entries);
    if (!passed)
    {
        std::fprintf(stderr, "Image loader mode %d, status %d\n", mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Load the reference folder and exercise the selected provider in both engines.
 * RU: Прочитать каталог эталона и проверить выбранного поставщика в обоих движках. */
int main(int argc, char **argv)
{
    if (argc != 3 || (std::strcmp(argv[2], "buffer") && std::strcmp(argv[2], "stream")))
    {
        return EXIT_FAILURE;
    }
    const std::string root = std::string(argv[1]) + "/";
    const Bytes movie = read(root + "Test-v9.swf");
    const char *const names[] = {"test.jpg", "test.png", "test_rgba.png"};
    Images images;
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        Image image = {names[i], read(root + names[i])};
        if (image.bytes.empty())
        {
            return EXIT_FAILURE;
        }
        images.push_back(image);
    }
    std::ifstream oracle((root + "output.txt").c_str());
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(oracle, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (movie.empty() || expected.empty() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool stream = !std::strcmp(argv[2], "stream");
    const bool interpreter = verify(runtime, FVM_EXECUTION_INTERPRETER, movie, images, expected, stream);
    const bool jit = verify(runtime, FVM_EXECUTION_JIT, movie, images, expected, stream);
    fvm_runtime_destroy(runtime);
    return interpreter && jit ? EXIT_SUCCESS : EXIT_FAILURE;
}

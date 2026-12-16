/* Copyright (c) 2026 bhgv
 * EN: Drive AS3 Tab and image loading through production host entry points.
 * RU: Проверить Tab и загрузку изображений AS3 через штатные точки входа хоста.
 */
#include "avm2_fixture.hpp"
#include "../src/capi/swf_image_internal.h"
#include "flashvm/execution_mode.h"
#include "flashvm/clip_actions.h"
#include "flashvm/jit.h"
#include "flashvm/keyboard.h"
#include "zlib.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const char *const TabTrace[] = {
    "tab|enabled|true|true|true",
    "tab|properties|true|70000|false",
    "tab|stage|false|-1|false|true",
    "tab|stage tabEnabled|2071", "tab|stage tabIndex|2071",
    "tab|blocked document|true", "tab|restored document|true",
    "tab|stage focus in|true|true|2", "tab|stage selected|true", "tab|stage keyboard|true|2",
    "tab|preview|first|false|9|true", "tab|stage focus out|first|2", "tab|enter|first",
    "tab|preview|second|false|9|true",
    "tab|preview|second|false|9|true", "tab|enter|second",
    "tab|preview|first|true|9|true", "tab|enter|first",
    "tab|preview|second|true|9|true", "tab|enter|second"
}; /* Includes cancelled forward traversal and reverse wrap. */

const char *const ImageTrace[] = {
    "image|open|true", "image|progress|true", "image|init|2|1|true|true|true|image/png",
    "image|complete", "image|unload|true", "image|open|true", "image|progress|true", "image|error|true"
}; /* PNG and a replacement containing only its signature. */

struct Image
{
    Bytes png;               /* Encoded VFS fixture owned until teardown. */
    unsigned int released;   /* Count of completed host borrows. */
    bool truncated;          /* Whether the active stream serves only the signature. */
};

const size_t ImageChunk = 7; /* Split PNG signatures, chunk headers and the final CRC. */


/* EN: Append a 32-bit network-order PNG field.
 * RU: Записать 32-битное поле PNG в сетевом порядке. */
void word(Bytes &image, unsigned long value)
{
    for (int shift = 24; shift >= 0; shift -= 8)
    {
        image.push_back(static_cast<unsigned char>(value >> shift));
    }
}


/* EN: Append a PNG chunk with an independently computed CRC over type and bytes.
 * RU: Записать блок PNG с вычисленной контрольной суммой типа и данных. */
void chunk(Bytes &image, const char *type, const unsigned char *data, size_t count)
{
    word(image, static_cast<unsigned long>(count));
    const size_t start = image.size();
    image.insert(image.end(), type, type + 4);
    if (count)
    {
        image.insert(image.end(), data, data + count);
    }
    word(image, crc32(0, &image[start], static_cast<uInt>(4 + count)));
}


/* EN: Encode one unfiltered RGBA row of red and semi-transparent green.
 * RU: Кодировать строку RGBA с красным и полупрозрачным зелёным. */
bool encode(Image &image)
{
    const unsigned char signature[] = {137, 'P', 'N', 'G', 13, 10, 26, 10};
    const unsigned char header[] = {0, 0, 0, 2, 0, 0, 0, 1, 8, 6, 0, 0, 0};
    const unsigned char row[] = {0, 255, 0, 0, 255, 0, 255, 0, 128};
    unsigned char compressed[64];
    uLongf length = sizeof(compressed);
    if (compress2(compressed, &length, row, sizeof(row), Z_BEST_SPEED) != Z_OK)
    {
        return false;
    }
    image.png.assign(signature, signature + sizeof(signature));
    chunk(image.png, "IHDR", header, sizeof(header));
    chunk(image.png, "IDAT", compressed, length);
    chunk(image.png, "IEND", 0, 0);
    image.released = 0;
    return true;
}


/* EN: Count a VFS borrow released by the owner after decode.
 * RU: Учесть возврат заимствованных байтов VFS после декодирования. */
void release(void *state)
{
    ++static_cast<Image *>(state)->released;
}


/* EN: Lend a complete or truncated PNG from the test mount.
 * RU: Выдать полный или усечённый PNG из тестового монтирования. */
FVM_Result read_image(const char *base, const char *name, FVM_SWFLibrarySource *out, void *state)
{
    const bool good = !std::strcmp(name, "pixels.png");
    if (std::strcmp(base, "/fixture/root.swf") || (!good && std::strcmp(name, "truncated.png")))
    {
        return FVM_NOT_FOUND;
    }
    Image &image = *static_cast<Image *>(state);
    out->bytes = &image.png[0];
    out->size = good ? image.png.size() : 8;
    out->location = good ? "/fixture/pixels.png" : "/fixture/truncated.png";
    out->release = release;
    out->release_userdata = state;
    return FVM_OK;
}


/* EN: Deliver an encoded chunk without retaining the caller's buffer.
 * RU: Доставить порцию файла без удержания буфера вызывающей стороны. */
FVM_Result read_image_chunk(void *state, size_t offset, void *out, size_t capacity, size_t *used)
{
    const Image &image = *static_cast<Image *>(state);
    const size_t size = image.truncated ? 8 : image.png.size();
    if (offset >= size || capacity != size - offset)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *used = capacity < ImageChunk ? capacity : ImageChunk;
    std::memcpy(out, &image.png[offset], *used);
    return FVM_OK;
}


/* EN: Open one incrementally delivered PNG and retain Image until release.
 * RU: Открыть PNG с порционной доставкой и удерживать Image до release. */
FVM_Result open_image(const char *base, const char *name, FVM_SWFLibraryStream *out, void *state)
{
    FVM_SWFLibrarySource source = {};
    const FVM_Result result = read_image(base, name, &source, state);
    if (result == FVM_OK)
    {
        Image &image = *static_cast<Image *>(state);
        image.truncated = source.size == 8;
        out->size = source.size;
        out->location = source.location;
        out->read = read_image_chunk;
        out->release = release;
        out->state = state;
    }
    return result;
}


/* EN: Check that the decoder allocates private pixels before IEND and keeps
 * their budget charged when it rejects a subsequent CRC.
 * RU: Проверить выделение скрытых пикселей до IEND и учёт памяти после
 * поздней ошибки CRC. */
bool incremental_image(const Image &image)
{
    FVM_SWFPngStream *stream = 0;
    if (fvm_swf_png_stream_create(image.png.size(), &stream) != FVM_OK)
    {
        return false;
    }
    const size_t before_end = image.png.size() - 12;
    unsigned width, height;
    bool valid = fvm_swf_png_stream_feed(stream, &image.png[0], before_end, 8) == FVM_OK &&
        fvm_swf_png_stream_bytes(stream) == 8 && !fvm_swf_png_stream_pixels(stream, &width, &height);
    Bytes corrupt = image.png;
    corrupt[corrupt.size() - 1] ^= 1;
    valid = valid && fvm_swf_png_stream_feed(stream, &corrupt[0], corrupt.size(), 0) == FVM_INVALID_ARGUMENT &&
        fvm_swf_png_stream_bytes(stream) == 8 && !fvm_swf_png_stream_pixels(stream, &width, &height);
    fvm_swf_png_stream_destroy(stream);
    return valid;
}


/* EN: Dispatch Tab or Shift+Tab with the platform's virtual-key snapshot.
 * RU: Доставить Tab или Shift+Tab со снимком виртуальных клавиш платформы. */
FVM_Result tabs(FVM_Context *context, FVM_Object *root)
{
    FVM_KeyboardState state = {};
    state.struct_size = sizeof(state);
    FVM_Result result = fvm_movieclip_dispatch_key_press(context, root, FVM_CLIP_KEY_TAB);
    if (result != FVM_OK)
    {
        return result;
    }
    state.last_code = FVM_KEY_ESCAPE;
    state.down[FVM_KEY_ESCAPE] = 1;
    result = fvm_input_dispatch_key_listeners(context, &state, 1);
    if (result != FVM_OK)
    {
        return result;
    }
    state.down[FVM_KEY_ESCAPE] = 0;
    state.last_code = FVM_KEY_TAB;
    state.down[FVM_KEY_TAB] = 1;
    for (unsigned int i = 0; i < 5; ++i)
    {
        state.down[FVM_KEY_SHIFT] = i >= 3;
        result = fvm_input_dispatch_keyboard(context, &state, 1);
        if (result == FVM_OK)
        {
            result = fvm_movieclip_dispatch_key_press(context, root, FVM_CLIP_KEY_TAB);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN: Verify one fixture in one VM and require the selected executor.
 * RU: Проверить один фильм в отдельной VM с заданным исполнителем. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &swf, bool loader, bool streaming)
{
    FVM_Context *context = 0;
    Image image;
    if (swf.empty() || !encode(image) || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    unsigned width, height;
    unsigned char *pixels = 0;
    const bool codec = fvm_swf_decode_png(&image.png[0], image.png.size(), 8, &width, &height, &pixels) == FVM_OK;
    std::free(pixels);
    Trace output;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (loader && result == FVM_OK)
    {
        result = fvm_swf_set_library_reader(context, "/fixture/root.swf", read_image, &image);
        if (result == FVM_OK && streaming)
        {
            result = fvm_swf_set_library_stream_reader(context, open_image, &image);
        }
    }
    if (result == FVM_OK)
    {
        result = first_frame(swf, output, context);
    }
    if (loader)
    {
        const size_t turns = streaming ? image.png.size() / ImageChunk + 5 : 3;
        for (size_t tick = 0; result == FVM_OK && tick < turns; ++tick)
        {
            result = fvm_movieclip_advance(context, output.root, 1);
        }
    }
    else if (result == FVM_OK)
    {
        result = tabs(context, output.root);
    }
    const char *const unavailable[] = {"image|open|true", "image|progress|true", "image|error|true"};
    const char *const *expected = loader ? (codec ? ImageTrace : unavailable) : TabTrace;
    const size_t count = loader ? (codec ? sizeof(ImageTrace) : sizeof(unavailable)) : sizeof(TabTrace);
    std::vector<std::string> transcript(expected, expected + count / sizeof(*expected));
    if (streaming && codec)
    {
        transcript.insert(transcript.begin() + 1, (image.png.size() - 1) / ImageChunk, "image|progress|false");
        transcript[transcript.size() - 2] = "image|progress|false";
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK &&
        (!streaming || (codec && incremental_image(image))) && output.lines == transcript &&
        (!loader || image.released == (codec ? 2 : 1)) && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    std::printf("AVM2 %s mode %d on %s, PNG %d, status %d, %s\n", loader ? "Loader image" : "Tab",
        mode, fvm_jit_backend_name(), codec, result, passed ? "PASS" : "FAIL");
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


/* EN: Take Tab and Loader movies, or --stream-png with the Loader movie.
 * RU: Принять фильмы Tab и Loader либо --stream-png и фильм Loader. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool streaming = !std::strcmp(argv[1], "--stream-png");
    bool passed = true;
    for (int i = streaming ? 2 : 1; i < argc; ++i)
    {
        std::ifstream input(argv[i], std::ios::binary);
        const Bytes swf((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        passed = run(runtime, FVM_EXECUTION_INTERPRETER, swf, i == 2, streaming) &&
            run(runtime, FVM_EXECUTION_JIT, swf, i == 2, streaming) && passed;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

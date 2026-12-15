/* Copyright (c) 2026 bhgv
 * EN: Check fragmented GIF/JPEG decoding and Loader event order in both engines.
 * RU: Проверить дробление GIF/JPEG и порядок событий Loader в обоих движках.
 */
#define FVM_PNG_GIF_FIXTURE_ONLY
#include "image_codecs_swf_png_gif.cpp"
#include "avm2_fixture.hpp"
#include "../src/standard/bitmap_stream.hpp"
#include "flashvm/jit.h"
#include <fstream>
#include <iterator>
#include <sstream>

namespace
{

const size_t ReplyBytes = 7; /* Split headers, markers, palette blocks and compressed data. */
const size_t PixelBytes = 8U * 8U * 4U; /* Expected RGBA output for the encoder fixtures. */

struct Image
{
    const Bytes &encoded; /* Resource owned by the test. */
    size_t size;          /* Exact announced size of the active file. */
    unsigned released;    /* Number of released leases. */


    /* EN: Prepare a fixture mount for bytes. RU: Подготовить тестовое монтирование bytes. */
    explicit Image(const Bytes &bytes) : encoded(bytes), size(0), released(0)
    {
    }
};


/* EN: Add a nonessential APP15 marker that must be skipped across feeds.
 * RU: Вставить необязательный APP15, который нужно пропустить между порциями. */
Bytes jpeg_with_metadata(bool progressive, bool arithmetic = false)
{
    const Bytes original = jpeg_fixture(true, progressive, arithmetic);
    const unsigned char marker[] = {255, 239, 0, 113}; /* APP15, length including the length field. */
    const size_t payload = 111;
    Bytes result(original.size() + sizeof(marker) + payload);
    std::memcpy(result.begin(), original.begin(), 2);
    std::memcpy(result.begin() + 2, marker, sizeof(marker));
    std::memset(result.begin() + 2 + sizeof(marker), 0x42, payload);
    std::memcpy(result.begin() + 2 + sizeof(marker) + payload, original.begin() + 2, original.size() - 2);
    return result;
}


/* EN: Verify exact RGBA values independently of the decoders' complete-input path.
 * RU: Сверить точные значения RGBA независимо от декодирования полного файла. */
bool matches(const unsigned char *pixels, bool gif)
{
    const unsigned char gray[] = {64, 64, 64, 255};
    const unsigned char red[] = {255, 0, 0, 255};
    const unsigned char clear[] = {0, 0, 0, 0};
    for (size_t y = 0; y < 8; ++y)
    {
        for (size_t x = 0; x < 8; ++x)
        {
            const unsigned char *expected = gif ? ((x + y) % 2 ? red : clear) : gray;
            if (std::memcmp(pixels + (y * 8 + x) * 4, expected, 4))
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Feed one fixture in fragments, checking private partial output and final pixels.
 * RU: Подать тестовый ресурс порциями и проверить закрытый буфер и итоговые пиксели. */
bool fragments(const Bytes &encoded, size_t step, bool gif)
{
    FVM_BitmapStream stream;
    const FVM_BitmapImageFormat format = gif ? FVM_BITMAP_IMAGE_GIF : FVM_BITMAP_IMAGE_JPEG;
    if (stream.open(format, encoded.size()) != FVM_OK)
    {
        return false;
    }
    unsigned width, height;
    bool allocated_early = false;
    for (size_t ready = step; ready < encoded.size(); ready += step)
    {
        const FVM_Result result = stream.feed(encoded.begin(), ready, PixelBytes - stream.bytes());
        if (result != FVM_OK || stream.pixels(width, height))
        {
            std::fprintf(stderr, "%s fragment ending at %lu: status %d\n", gif ? "GIF" : "JPEG",
                static_cast<unsigned long>(ready), result);
            return false;
        }
        allocated_early = allocated_early || stream.bytes() == PixelBytes;
    }
    const FVM_Result result = stream.feed(encoded.begin(), encoded.size(), PixelBytes - stream.bytes());
    if ((!allocated_early && step == 1) || result != FVM_OK)
    {
        std::fprintf(stderr, "%s final fragment (step %lu): status %d, allocated before EOF %d\n",
            gif ? "GIF" : "JPEG", static_cast<unsigned long>(step), result, allocated_early);
        return false;
    }
    const unsigned char *pixels = stream.pixels(width, height);
    const bool valid = pixels && width == 8 && height == 8 && matches(pixels, gif);
    if (!valid)
    {
        std::fprintf(stderr, "%s final pixels (step %lu): %u x %u\n",
            gif ? "GIF" : "JPEG", static_cast<unsigned long>(step), width, height);
    }
    return valid;
}


/* EN: Verify that the pixel budget rejects the allocation during a partial feed.
 * RU: Проверить отказ по лимиту пикселей во время незавершённой загрузки. */
bool budget(const Bytes &encoded, bool gif)
{
    FVM_BitmapStream stream;
    const FVM_BitmapImageFormat format = gif ? FVM_BITMAP_IMAGE_GIF : FVM_BITMAP_IMAGE_JPEG;
    const FVM_Result opened = stream.open(format, encoded.size());
    const FVM_Result fed = opened == FVM_OK ? stream.feed(encoded.begin(), encoded.size() - 1, PixelBytes - 1) : opened;
    return fed == FVM_OUT_OF_MEMORY && !stream.bytes();
}


/* EN: Generate deterministic palette data with enough variation to fill the GIF dictionary.
 * RU: Сгенерировать воспроизводимые индексы с достаточным разнообразием для заполнения словаря GIF. */
unsigned palette_index(unsigned long &state)
{
    state = (state * 1664525UL + 1013904223UL) & 0xffffffffUL;
    return static_cast<unsigned>(state >> 24);
}


/* EN: Use giflib to encode an image with 12-bit codes and dictionary clears, then check every pixel.
 * RU: Записать giflib-ом GIF с 12-битными кодами и сбросами словаря, затем сверить каждый пиксель. */
bool wide_gif()
{
    const unsigned side = 128;
    const size_t budget = side * side * 4U;
    TestImageBytes encoded;
    encoded.size = 0;
    GifColorType colors[256];
    for (unsigned i = 0; i < 256; ++i)
    {
        colors[i].Red = static_cast<unsigned char>(i);
        colors[i].Green = 0;
        colors[i].Blue = 255;
    }
    ColorMapObject *palette = GifMakeMapObject(256, colors);
    int error = 0;
    GifFileType *gif = palette ? EGifOpen(&encoded, gif_write, &error) : 0;
    bool written = gif && EGifPutScreenDesc(gif, side, side, 8, 0, palette) == GIF_OK &&
        EGifPutImageDesc(gif, 0, 0, side, side, false, 0) == GIF_OK;
    unsigned long sequence = 1;
    for (unsigned y = 0; written && y < side; ++y)
    {
        GifPixelType row[side];
        for (unsigned x = 0; x < side; ++x)
        {
            row[x] = static_cast<GifPixelType>(palette_index(sequence));
        }
        written = EGifPutLine(gif, row, side) == GIF_OK;
    }
    if (gif && EGifCloseFile(gif, &error) != GIF_OK)
    {
        written = false;
    }
    GifFreeMapObject(palette);
    FVM_BitmapStream stream;
    if (!written || stream.open(FVM_BITMAP_IMAGE_GIF, encoded.size) != FVM_OK)
    {
        return false;
    }
    for (size_t ready = 1; ready <= encoded.size; ++ready)
    {
        if (stream.feed(encoded.data, ready, budget - stream.bytes()) != FVM_OK)
        {
            return false;
        }
    }
    unsigned width, height;
    const unsigned char *pixels = stream.pixels(width, height);
    if (!pixels || width != side || height != side)
    {
        return false;
    }
    sequence = 1;
    for (size_t i = 0; i < budget; i += 4)
    {
        if (pixels[i] != palette_index(sequence) || pixels[i + 1] || pixels[i + 2] != 255 || pixels[i + 3] != 255)
        {
            return false;
        }
    }
    return true;
}


/* EN: Return one bounded data reply from the borrowed mount state.
 * RU: Вернуть одну ограниченную порцию из заимствованного состояния VFS. */
FVM_Result read_image(void *state, size_t offset, void *bytes, size_t capacity, size_t *used)
{
    const Image &image = *static_cast<Image *>(state);
    if (offset >= image.size || capacity != image.size - offset)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *used = capacity < ReplyBytes ? capacity : ReplyBytes;
    std::memcpy(bytes, image.encoded.begin() + offset, *used);
    return FVM_OK;
}


/* EN: Count retirement of a mount lease without freeing its borrowed state.
 * RU: Учесть завершение потока без освобождения заимствованного состояния. */
void release_image(void *state)
{
    ++static_cast<Image *>(state)->released;
}


/* EN: Announce either the exact image extent or a file missing its last byte.
 * RU: Объявить точный размер изображения либо размер без последнего байта. */
FVM_Result open_image(const char *, const char *path, FVM_SWFLibraryStream *out, void *state)
{
    const bool good = !std::strcmp(path, "pixels");
    if (!good && std::strcmp(path, "broken"))
    {
        return FVM_NOT_FOUND;
    }
    Image &image = *static_cast<Image *>(state);
    image.size = image.encoded.size() - (good ? 0U : 1U);
    out->location = good ? "/fixtures/pixels" : "/fixtures/broken";
    out->size = image.size;
    out->state = state;
    out->read = read_image;
    out->release = release_image;
    return FVM_OK;
}


/* EN: Add progress expected for size bytes. Include the last chunk on success only.
 * RU: Добавить ожидаемый прогресс для size байтов. Включить последнюю порцию при успехе. */
void progress(std::vector<std::string> &trace, size_t size, bool complete)
{
    for (size_t offset = 0; offset < size;)
    {
        const size_t remaining = size - offset;
        offset += remaining < ReplyBytes ? remaining : ReplyBytes;
        if (offset != size || complete)
        {
            std::ostringstream line;
            line << "progress|" << offset << "|" << size << "|true";
            trace.push_back(line.str());
        }
    }
}


/* EN: Verify an actual Loader.load through its VFS and check JIT entry counts.
 * RU: Проверить штатный Loader.load через VFS и счётчики входа в JIT. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode, const avm2_test::Bytes &movie, const Bytes &encoded, bool gif)
{
    FVM_Context *context = 0;
    Image image(encoded);
    avm2_test::Trace output;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = fvm_swf_set_library_stream_reader(context, open_image, &image);
    }
    if (result == FVM_OK)
    {
        result = avm2_test::first_frame(movie, output, context);
    }
    for (size_t tick = 0; result == FVM_OK && tick < 2 * encoded.size() / ReplyBytes + 6 && image.released < 2; ++tick)
    {
        result = fvm_movieclip_advance(context, output.root, 1);
    }
    std::vector<std::string> expected(1, "open|true");
    progress(expected, encoded.size(), true);
    expected.push_back(gif ? "init|8|8|0|4294901760|4294901760|image/gif" :
        "init|8|8|4282400832|4282400832|4282400832|image/jpeg");
    expected.push_back("complete");
    expected.push_back("unload|true");
    expected.push_back("open|true");
    progress(expected, encoded.size() - 1, false);
    expected.push_back("error|true");
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK && image.released == 2 && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
    if (!passed)
    {
        size_t first = 0;
        while (first < expected.size() && first < output.lines.size() && output.lines[first] == expected[first])
        {
            ++first;
        }
        std::fprintf(stderr, "Loader %s mode %d status %d, first differing trace %lu: expected %s, received %s\n",
            gif ? "GIF" : "JPEG", mode, result, static_cast<unsigned long>(first),
            first < expected.size() ? expected[first].c_str() : "(end)",
            first < output.lines.size() ? output.lines[first].c_str() : "(end)");
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Run codec regressions and, with a movie argument, the AS3 Loader scenarios.
 * RU: Запустить регрессии кодеков, а при наличии фильма проверить Loader AS3. */
int main(int argc, char **argv)
{
    const Bytes cases[] = {gif_fixture(true, false, true), jpeg_with_metadata(false), jpeg_with_metadata(true),
        jpeg_with_metadata(false, true)};
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
    {
        if (!fragments(cases[i], 1, !i) || !fragments(cases[i], ReplyBytes, !i) || !budget(cases[i], !i))
        {
            std::fprintf(stderr, "Incremental image fixture %lu failed\n", static_cast<unsigned long>(i));
            return EXIT_FAILURE;
        }
    }
    if (argc == 1)
    {
        if (!wide_gif())
        {
            std::fprintf(stderr, "GIF dictionary growth and clear fixture failed\n");
            return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[1], std::ios::binary);
    const avm2_test::Bytes movie((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (movie.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = true;
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
    {
        passed = playback(runtime, FVM_EXECUTION_INTERPRETER, movie, cases[i], !i) &&
            playback(runtime, FVM_EXECUTION_JIT, movie, cases[i], !i) && passed;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

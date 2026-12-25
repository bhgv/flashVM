/* Copyright (c) 2026 bhgv
 * EN: Exercise SWF 10 JPEG4 alpha resources in the shared timeline and both execution modes.
 * RU: Проверить JPEG4 с альфа-каналом в SWF 10, в общей шкале и обоих режимах выполнения.
 */
#define FVM_PNG_GIF_FIXTURE_ONLY
#include "image_codecs_swf_png_gif.cpp"
#include "flashvm/swf.h"
#include "flashvm/execution_mode.h"

namespace
{

/* EN: Insert JPEG4's deblock parameter between the offset and image.
 * RU: Вставить параметр DeblockParam JPEG4 между смещением и изображением. */
Bytes resource()
{
    const Bytes old = jpeg_resource(jpeg_fixture(), true);
    Bytes value;
    for (size_t i = 0; i < old.size(); ++i)
    {
        if (i == 6)
        {
            u16(value, 0);
        }
        value.push_back(old[i]);
    }
    return value;
}


/* EN: Make an AS3 movie with a texture-filled shape and a real ABC initializer.
 * RU: Собрать AS3-фильм с текстурной фигурой и настоящим инициализатором ABC. */
Bytes fixture(const Bytes &image, unsigned char version)
{
    Bytes tags, empty, attributes, abc;
    const unsigned char code[] = {
        0, 0, 0, 0, 0, 16, 0, 46, 0, 0, 0, 0, 0, 0, 0, 0,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0,
        1, 0, 1, 1, 0, 1, 1, 0x47, 0, 0
    };
    u32(attributes, 8);
    tag(tags, 69, attributes);
    for (size_t i = 0; i < sizeof(code); ++i)
    {
        abc.push_back(code[i]);
    }
    tag(tags, 82, abc);
    tag(tags, 90, image);
    tag(tags, 32, bitmap_shape(0x43));
    tag(tags, 26, place(2 | 4, 1, 9, 0, 0));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes swf = movie(tags, 1);
    swf[3] = version;
    return swf;
}


/* EN: Wrap the same movie body in one zlib stream, preserving the SWF length.
 * RU: Сжать то же тело фильма одним потоком zlib, сохранив длину SWF. */
Bytes compressed(const Bytes &swf)
{
    uLongf length = compressBound(swf.size() - 8);
    Bytes value(length + 8);
    std::memcpy(value.begin(), swf.begin(), 8);
    value[0] = 'C';
    if (compress2(value.begin() + 8, &length, swf.begin() + 8, swf.size() - 8, Z_BEST_COMPRESSION) != Z_OK)
    {
        return Bytes();
    }
    value.resize(length + 8);
    return value;
}


/* EN: Verify exact alpha, bounds and transactional output on malformed JPEG4.
 * RU: Проверить альфа-канал, границы и сохранение результата при ошибке JPEG4. */
bool decode(const Bytes &source)
{
    FVM_SWFBitmap out;
    if (fvm_swf_read_jpeg(source.begin(), source.size(), 90, 10, 1024, out) != FVM_OK ||
        out.id != 7 || out.width != 8 || out.height != 8 || !out.transparent ||
        out.pixels.size() != 256 || out.pixels[3] != 0 || out.pixels[7] != 128 || out.pixels[255] != 255)
    {
        return false;
    }
    for (size_t n = 0; n < source.size(); ++n)
    {
        if (fvm_swf_read_jpeg(source.begin(), n, 90, 10, 1024, out) != FVM_INVALID_ARGUMENT ||
            out.id != 7 || out.pixels.size() != 256 || out.pixels[7] != 128)
        {
            return false;
        }
    }
    Bytes bad = source;
    bad[2] = bad[3] = bad[4] = bad[5] = 255;
    if (fvm_swf_read_jpeg(bad.begin(), bad.size(), 90, 10, 1024, out) != FVM_INVALID_ARGUMENT ||
        fvm_swf_read_jpeg(source.begin(), source.size(), 90, 9, 1024, out) != FVM_INVALID_ARGUMENT ||
        fvm_swf_read_jpeg(source.begin(), source.size(), 90, 10, 255, out) != FVM_OUT_OF_MEMORY)
    {
        return false;
    }
    bad = source;
    bad[7] = 1;
    if (fvm_swf_read_jpeg(bad.begin(), bad.size(), 90, 10, 1024, out) != FVM_UNSUPPORTED)
    {
        return false;
    }
    bad = source;
    bad.push_back(0);
    return fvm_swf_read_jpeg(bad.begin(), bad.size(), 90, 10, 1024, out) == FVM_INVALID_ARGUMENT &&
        out.id == 7 && out.pixels.size() == 256 && out.pixels[7] == 128;
}


/* EN: PNG/GIF carry their own alpha; JPEG4's deblocking field is ignored.
 * RU: PNG/GIF имеют свой альфа-канал; DeblockParam JPEG4 не применяется. */
bool embedded_images()
{
    const Bytes images[] = {png_fixture(), gif_fixture(), gif_fixture(true)};
    for (size_t i = 0; i < sizeof(images) / sizeof(images[0]); ++i)
    {
        Bytes source;
        u16(source, 7);
        u32(source, (unsigned long)images[i].size());
        u16(source, 256);
        append(source, images[i]);
        FVM_SWFBitmap decoded;
        if (fvm_swf_read_jpeg(source.begin(), source.size(), 90, 10, 1024, decoded) != FVM_OK ||
            decoded.width != 8 || decoded.height != 8 || !decoded.transparent || decoded.pixels[3] != 0)
        {
            return false;
        }
        source.push_back(0);
        if (fvm_swf_read_jpeg(source.begin(), source.size(), 90, 10, 1024, decoded) != FVM_INVALID_ARGUMENT)
        {
            return false;
        }
    }
    return true;
}


/* EN: Run the initializer in the requested engine and render through the same native bitmap path.
 * RU: Выполнить инициализатор выбранным движком и отрисовать общим нативным кодом растров. */
bool playback(const Bytes &swf, const Bytes &bad, const Bytes &unsupported, FVM_ExecutionMode mode)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return false;
    }
    bool ran = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_OK &&
        fvm_movieclip_advance(context, root, 1) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK;
    if (ran)
    {
        /* A failed detached import must not replace the live root or its bitmap. */
        FVM_Object *rejected = 0, *current = 0;
        ran = fvm_movieclip_load_swf(context, bad.begin(), bad.size(), "bad", &rejected) == FVM_INVALID_ARGUMENT &&
            !rejected && fvm_movieclip_load_swf(context, unsupported.begin(), unsupported.size(), "unsupported", &rejected) ==
            FVM_UNSUPPORTED && !rejected && fvm_swf_root(context, &current) == FVM_OK && current == root;
        unsigned char pixels[16 * 16 * 4];
        std::memset(pixels, 0, sizeof(pixels));
        FVM_RasterSurface surface = {pixels, 16, 16, 64};
        const unsigned char *p = pixels + 4 * (4 * 16 + 4);
        ran = ran && fvm_movieclip_render(context, root, &surface) == FVM_OK &&
            p[0] >= 126 && p[0] <= 130 && p[1] >= 62 && p[1] <= 66 && p[2] >= 30 && p[2] <= 34 &&
            p[3] == 128 && pixels[0] == 0 && pixels[1] == 0 && pixels[2] == 0 && pixels[3] == 0 &&
            (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                stats.native_entries == 1 && stats.fallbacks == 0 : stats.interpreter_entries == 1);
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return ran;
}
}


/* EN: Run resource, version and native execution checks.
 * RU: Выполнить проверки ресурса, версии и нативного выполнения. */
int main()
{
    Bytes image = resource(), swf = fixture(image, 10), old = fixture(image, 9);
    Bytes cws = compressed(swf), bad_image = image, deblock_image = image;
    bad_image.push_back(0);
    deblock_image[7] = 1;
    const Bytes bad = fixture(bad_image, 10), unsupported = fixture(deblock_image, 10);
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    if (!decode(image) || !embedded_images() || fvm_swf_inspect(old.begin(), old.size(), &info) != FVM_INVALID_ARGUMENT ||
        fvm_swf_inspect(swf.begin(), swf.size(), &info) != FVM_OK || info.version != 10 ||
        cws.empty() || !playback(swf, bad, unsupported, FVM_EXECUTION_INTERPRETER) ||
        !playback(swf, bad, unsupported, FVM_EXECUTION_JIT) ||
        !playback(cws, bad, unsupported, FVM_EXECUTION_INTERPRETER) ||
        !playback(cws, bad, unsupported, FVM_EXECUTION_JIT))
    {
        std::fputs("JPEG4 verification failed\n", stderr);
        return EXIT_FAILURE;
    }
    std::puts("PASS JPEG4 SWF 10 alpha, bounds, version and interpreter/JIT");
    return EXIT_SUCCESS;
}

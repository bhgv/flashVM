/* Copyright (c) 2026 bhgv
 * EN: Drive real embedded packets through the SWF timeline and display list.
 * RU: Проверить настоящие встроенные пакеты через шкалу и список отображения SWF.
 */
#define FVM_SCENE_FIXTURE_ONLY
#include "swf_scene.cpp"
#include "flashvm/swf.h"
#include "../src/swf/video.hpp"

namespace
{


/* EN: Stop at the operation or sample that disagreed. / RU: Указать операцию или неверный цвет. */
void expect(bool condition, const char *description)
{
    if (!condition)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Two synthetic 16x16 frames encoded with FFmpeg using red then blue RGB24 input.
 * RU: Два синтетических кадра 16x16, закодированных FFmpeg из красного и синего RGB24. */
const unsigned char spark_red[] = {0, 0, 0x84, 0, 8, 8, 0x11, 0x26, 0xa2, 0xa2, 0xa2, 0xa2, 0xb5, 0xe0};
const unsigned char spark_blue[] = {0, 0, 0x84, 0x3c, 8, 8, 0x11, 0x26, 0x52, 0x52, 0x52, 0x53, 0xe0, 0xdc};
const unsigned char screen_red[] = {0x30, 0x10, 0x30, 0x10, 0, 0x11, 0x78, 0xda, 0x63, 0x60, 0xf8, 0xcf,
    0x30, 0x8a, 0x46, 0xd1, 0x48, 0x45, 0, 0x19, 0xe2, 0xff, 1};
const unsigned char screen_blue[] = {0x30, 0x10, 0x30, 0x10, 0, 0x11, 0x78, 0xda, 0xfb, 0xcf, 0xc0, 0xf0,
    0x7f, 0x14, 0x8d, 0xa2, 0x91, 0x8a, 0, 0x18, 0, 0xff, 1};
const unsigned char screen2_red[] = {0x30, 0x10, 0x30, 0x10, 0, 0, 0x0d, 0x10, 0x78, 0xda, 0xe3, 0xe2,
    0x1a, 0xd9, 0, 0, 6, 0x4b, 0x0a, 1};
const unsigned char screen2_blue[] = {0x30, 0x10, 0x30, 0x10, 0, 0, 0x0a, 0x11, 0x13, 0x19, 0xe1, 0,
    0, 0x12, 0x77, 0x1e, 1};

struct VideoFixture
{
    unsigned codec, version;                  /* Declared codec and SWF version. */
    const unsigned char *red, *blue;          /* First and second authored packets. */
    size_t red_size, blue_size;               /* Encoded packet sizes. */
};

const VideoFixture fixtures[] = {
    {FVM_VIDEO_SORENSON, 6, spark_red, spark_blue, sizeof(spark_red), sizeof(spark_blue)},
    {FVM_VIDEO_SCREEN, 7, screen_red, screen_blue, sizeof(screen_red), sizeof(screen_blue)},
    {FVM_VIDEO_SCREEN2, 8, screen2_red, screen2_blue, sizeof(screen2_red), sizeof(screen2_blue)}
};


/* EN: Place a video whose first packet is absent, creating a transparent frame before playback.
 * RU: Поставить видео без первого пакета, чтобы получить прозрачный кадр перед выводом. */
Bytes build(const VideoFixture &fixture, bool duplicate)
{
    Bytes tags, empty, definition;
    u16(definition, 0); /* Exercise the character ID used by FFmpeg's SWF muxer. */
    u16(definition, 4);
    u16(definition, 16);
    u16(definition, 16);
    definition.push_back(1);
    definition.push_back((unsigned char)fixture.codec);
    tag(tags, FVM_SWF_DEFINE_VIDEO, definition);
    tag(tags, 26, place(6, 1, 0, 20, 0));
    tag(tags, 1, empty);
    for (unsigned index = 1; index < 4; ++index)
    {
        Bytes selection = place(1, 1, 0, 0, 0);
        selection[0] |= 16;
        u16(selection, index);
        tag(tags, 26, selection);
        if (index < 3)
        {
            Bytes frame;
            u16(frame, 0);
            u16(frame, index);
            const unsigned char *packet = index == 1 ? fixture.red : fixture.blue;
            const size_t size = index == 1 ? fixture.red_size : fixture.blue_size;
            for (size_t byte = 0; byte < size; ++byte)
            {
                frame.push_back(packet[byte]);
            }
            tag(tags, FVM_SWF_VIDEO_FRAME, frame);
            if (duplicate && index == 1)
            {
                tag(tags, FVM_SWF_VIDEO_FRAME, frame);
            }
        }
        tag(tags, 1, empty);
    }
    tag(tags, 0, empty);
    Bytes bytes = movie(tags, 4);
    bytes[3] = (unsigned char)fixture.version;
    return bytes;
}


/* EN: Confirm the presented pixels including their placement transform.
 * RU: Проверить выведенные пиксели и преобразование экземпляра. */
void verify(FVM_Context *context, FVM_Object *root, unsigned color)
{
    unsigned char pixels[18 * 16 * 4] = {0};
    FVM_RasterSurface surface = {pixels, 18, 16, 18 * 4};
    const FVM_Result rendered = fvm_movieclip_render(context, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (rendered == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    expect(rendered == FVM_OK, "render video");
    const unsigned char *sample = pixels + (8 * 18 + 8) * 4;
    expect(pixels[(8 * 18) * 4 + 3] == 0, "apply the placement transform");
    if (color == 3)
    {
        expect(!sample[3], "rewind before the first packet clears the picture");
    }
    else
    {
        expect(sample[3] == 255 && sample[color] > 220 && sample[2 - color] < 30, "present the selected packet");
    }
}


/* EN: Transfer a playing clip and continue decoding in an independent context.
 * RU: Перенести играющий клип и продолжить декодирование в независимом контексте. */
void transfer(FVM_Context *context, FVM_Context *other, FVM_Object *root)
{
    FVM_Value value, copy;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = root;
    unsigned char *bytes = 0;
    size_t size = 0;
    expect(fvm_value_serialize(context, &value, &bytes, &size) == FVM_OK, "serialize a live video");
    expect(fvm_value_deserialize(other, bytes, size, &copy) == FVM_OK && copy.type == FVM_VALUE_OBJECT,
        "restore packets and the current picture");
    fvm_serialized_free(bytes);
    expect(fvm_gc_pin(other, copy.object) == FVM_OK, "retain restored clip");
    verify(other, copy.object, 0);
    expect(fvm_movieclip_advance(other, copy.object, 1) == FVM_OK, "reopen decoder in the destination");
    verify(other, copy.object, 2);
    verify(context, root, 0);
}


/* EN: Verify import policy, ordered playback, sparse frames and looping.
 * RU: Проверить импорт, порядок воспроизведения, пропуски и зацикливание. */
void run(FVM_Context *context, FVM_Context *other, const VideoFixture &fixture)
{
    Bytes bytes = build(fixture, false);
    FVM_Object *root = 0;
    const FVM_Result loaded = fvm_movieclip_load_swf(context, bytes.begin(), bytes.size(), "video", &root);
    if (!fvm_video_decoder_has(fixture.codec))
    {
        expect(loaded == FVM_UNSUPPORTED && !root, "missing decoder is explicit");
        return;
    }
    expect(loaded == FVM_OK && root, "import video");
    expect(fvm_gc_pin(context, root) == FVM_OK, "retain source clip");
    const unsigned colors[] = {3, 0, 2, 2, 3, 0};
    for (unsigned tick = 0; tick < sizeof(colors) / sizeof(colors[0]); ++tick)
    {
        expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "advance video timeline");
        verify(context, root, colors[tick]);
        if (tick == 1)
        {
            transfer(context, other, root);
        }
    }
    bytes = build(fixture, true);
    expect(fvm_movieclip_load_swf(context, bytes.begin(), bytes.size(), "duplicate", &root) == FVM_INVALID_ARGUMENT &&
        !root, "reject a duplicate frame number");
}
}


int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *other = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "create runtime");
    expect(fvm_context_create(runtime, &context) == FVM_OK && fvm_context_create(runtime, &other) == FVM_OK,
        "create independent contexts");
    expect(fvm_standard_install(context) == FVM_OK, "install the display runtime");
    for (size_t index = 0; index < sizeof(fixtures) / sizeof(fixtures[0]); ++index)
    {
        run(context, other, fixtures[index]);
    }
    fvm_context_destroy(other);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

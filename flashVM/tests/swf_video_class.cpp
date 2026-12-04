/* Copyright (c) 2026 bhgv
 * EN: Exercise authored AVM1 Video and bundled ScreenVideo across placement, clear and seek.
 * RU: Проверить AVM1 Video и встроенный ScreenVideo при размещении, очистке и перемотке.
 */
#define FVM_SCENE_FIXTURE_ONLY
#include "swf_scene.cpp"
#include "../src/swf/video.hpp"
#include "../src/standard/movieclip_video.hpp"
#include "../src/standard/bitmap_state.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/swf.h"
#include "flashvm/property.h"
#include <zlib.h>

namespace
{

/* Abort with the first failed Video contract. */
void expect(bool success, const char *check)
{
    if (!success)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, check);
        std::exit(EXIT_FAILURE);
    }
}


/* Append a 16-bit field in the ScreenVideo bitstream's big-endian order. */
void screen_word(Bytes &bytes, unsigned int value)
{
    bytes.push_back(static_cast<unsigned char>(value >> 8));
    bytes.push_back(static_cast<unsigned char>(value));
}


/* Write one tile with a known BGR color and an independent zlib stream. */
void tile(Bytes &packet, unsigned width, unsigned height, unsigned long rgb)
{
    Bytes raw(width * height * 3);
    for (size_t i = 0; i < raw.size(); i += 3)
    {
        raw[i] = static_cast<unsigned char>(rgb);
        raw[i + 1] = static_cast<unsigned char>(rgb >> 8);
        raw[i + 2] = static_cast<unsigned char>(rgb >> 16);
    }
    unsigned long count = compressBound(raw.size());
    Bytes compressed(count);
    expect(compress(compressed.begin(), &count, raw.begin(), raw.size()) == Z_OK, "compress fixture tile");
    compressed.resize(count);
    screen_word(packet, count);
    append(packet, compressed);
}


/* Write an 18-by-17 image crossing both boundaries of a 16-pixel block grid. */
Bytes packet(bool delta)
{
    Bytes bytes;
    screen_word(bytes, 18);
    screen_word(bytes, 17);
    if (delta)
    {
        for (unsigned int i = 0; i < 3; ++i)
        {
            screen_word(bytes, 0);
        }
        tile(bytes, 2, 1, 0xff00ff);
    }
    else
    {
        tile(bytes, 16, 16, 0xff0000);
        tile(bytes, 2, 16, 0x00ff00);
        tile(bytes, 16, 1, 0x0000ff);
        tile(bytes, 2, 1, 0xffff00);
    }
    return bytes;
}


/* Write a DefineVideoStream tag with the chosen extent and codec selector. */
void define(Bytes &tags, unsigned int id, unsigned int count, unsigned int width, unsigned int height, unsigned codec)
{
    Bytes bytes;
    u16(bytes, id);
    u16(bytes, count);
    u16(bytes, width);
    u16(bytes, height);
    bytes.push_back(0);
    bytes.push_back(static_cast<unsigned char>(codec));
    tag(tags, FVM_SWF_DEFINE_VIDEO, bytes);
}


/* Add the numbered packet of the fixture's second video symbol. */
void video_frame(Bytes &tags, unsigned int frame)
{
    Bytes encoded;
    u16(encoded, 2);
    u16(encoded, frame);
    append(encoded, packet(frame != 0));
    tag(tags, FVM_SWF_VIDEO_FRAME, encoded);
}


/* Encode a codec-free placeholder and a real two-frame ScreenVideo. */
Bytes fixture()
{
    Bytes tags, empty;
    define(tags, 1, 0, 7, 9, FVM_VIDEO_EMPTY);
    define(tags, 2, 2, 18, 17, FVM_VIDEO_SCREEN);
    video_frame(tags, 0);
    tag(tags, 26, place(0x22, 1, 1, 0, 0, "blank"));
    tag(tags, 26, place(0x22, 2, 2, 0, 0, "screen"));
    tag(tags, 1, empty);
    video_frame(tags, 1);
    Bytes modifier;
    modifier.push_back(0x11);
    u16(modifier, 2);
    u16(modifier, 1);
    tag(tags, 26, modifier);
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    return movie(tags, 2);
}


/* Read an ActionScript property through the ordinary native bridge. */
FVM_Value video_property(FVM_Context *context, FVM_Object *object, const char *name)
{
    FVM_Value value;
    expect(fvm_object_get(context, object, name, &value) == FVM_OK, name);
    return value;
}


/* Read one owned decoded bitmap pixel without introducing raster interpolation. */
unsigned long pixel(FVM_Object *clip, unsigned int x, unsigned int y)
{
    FVM_Object *data = 0, *symbol = 0, *surface = 0;
    expect(fvm_movieclip_video_state(clip, data, symbol) &&
        fvm_movieclip_storage::private_object(data, "swf_video_surface", surface) == FVM_OK, "video owns surface");
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(surface);
    expect(bitmap && x < bitmap->width && y < bitmap->height, "valid bitmap coordinate");
    const unsigned char *rgba = bitmap->pixels.begin() + (y * bitmap->width + x) * 4U;
    return (static_cast<unsigned long>(rgba[3]) << 24) | (static_cast<unsigned long>(rgba[0]) << 16) |
        (static_cast<unsigned long>(rgba[1]) << 8) | rgba[2];
}


/* Verify that the scene renderer sees the decoded picture and its cleared replacement. */
void render_pixel(FVM_Context *context, FVM_Object *root, unsigned long expected)
{
    unsigned char pixels[18 * 17 * 4] = {0};
    FVM_RasterSurface target = {pixels, 18, 17, 18 * 4};
    const FVM_Result result = fvm_movieclip_render(context, root, &target);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (result == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    const unsigned long actual = (static_cast<unsigned long>(pixels[3]) << 24) |
        (static_cast<unsigned long>(pixels[0]) << 16) | (static_cast<unsigned long>(pixels[1]) << 8) | pixels[2];
    expect(result == FVM_OK && actual == expected, "render the active or cleared surface");
}


/* Exercise one-time accessor setup after replacing Video.prototype. */
void replace_prototype(FVM_Context *context, FVM_Object *klass)
{
    FVM_Object *prototype = 0;
    expect(fvm_object_create(context, &prototype) == FVM_OK, "create a replacement Video prototype");
    const FVM_Value value = fvm_movieclip_storage::object(prototype);
    FVM_Value w;
    fvm_value_number(&w, 42);
    expect(fvm_object_set(context, prototype, "width", &w) == FVM_OK &&
        fvm_object_set(context, klass, "prototype", &value) == FVM_OK, "assign script prototype");
    Bytes tags, empty;
    define(tags, 1, 0, 7, 9, FVM_VIDEO_EMPTY);
    tag(tags, 26, place(0x22, 1, 1, 0, 0, "blank"));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    FVM_Object *root = load(context, tags, 1), *actual = 0;
    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "place from replacement prototype");
    FVM_Object *first = video_property(context, root, "blank").object;
    expect(first && fvm_object_get_prototype(context, first, &actual) == FVM_OK && actual == prototype &&
        video_property(context, first, "width").number == 0, "initialize replacement prototype on first placement");
    int deleted = 0;
    expect(fvm_object_delete(context, prototype, "width", &deleted) == FVM_OK && deleted, "delete a lazy accessor");
    FVM_Object *next = load(context, tags, 1);
    expect(fvm_movieclip_advance(context, next, 1) == FVM_OK &&
        video_property(context, video_property(context, next, "blank").object, "width").type == FVM_VALUE_UNDEFINED,
        "leave a deleted accessor absent on later placement");
}


/* Verify a corrupt packet leaves the previously decoded image intact. */
void malformed()
{
    FVM_VideoDecoder *decoder = 0;
    expect(fvm_video_decoder_create(FVM_VIDEO_SCREEN, 18, 17, 0, &decoder) == FVM_OK, "create portable decoder");
    Bytes initial = packet(false), damaged = packet(true), before, after;
    bool decoded = false;
    expect(fvm_video_decoder_push(decoder, initial.begin(), initial.size(), decoded) == FVM_OK && decoded &&
        fvm_video_decoder_pixels(decoder, before) == FVM_OK, "decode key image");
    decoded = false;
    expect(fvm_video_decoder_push(decoder, damaged.begin(), damaged.size() - 1, decoded) == FVM_INVALID_ARGUMENT &&
        !decoded && fvm_video_decoder_pixels(decoder, after) == FVM_OK &&
        after.size() == before.size() && !std::memcmp(after.begin(), before.begin(), before.size()),
        "reject truncated interframe without changing reference");
    fvm_video_decoder_destroy(decoder);
}
}


int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK, "initialize VM");
    Bytes bytes = fixture();
    FVM_Object *root = 0;
    expect(fvm_load_memory(context, bytes.begin(), bytes.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_OK && root, "load SWF 8 with empty and encoded Video");

    FVM_Value klass;
    expect(fvm_get_global(context, "Video", &klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT, "Video class");
    FVM_Object *prototype = video_property(context, klass.object, "prototype").object;
    FVM_Object *plain = 0;
    int own = 1;
    expect(fvm_construct(context, "Video", 0, 0, &plain) == FVM_OK &&
        fvm_object_has_own(context, prototype, "width", &own) == FVM_OK && !own, "new Video does not place a surface");
    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "decode the first authored frame");
    const FVM_Value blank = video_property(context, root, "blank"), screen = video_property(context, root, "screen");
    FVM_Object *actual = 0;
    expect(blank.type == FVM_VALUE_OBJECT && screen.type == FVM_VALUE_OBJECT &&
        fvm_object_get_prototype(context, screen.object, &actual) == FVM_OK && actual == prototype &&
        fvm_object_has_own(context, prototype, "width", &own) == FVM_OK && own, "place a named Video with lazy methods");
    expect(video_property(context, blank.object, "width").number == 0 && video_property(context, blank.object, "height").number == 0 &&
        video_property(context, screen.object, "width").number == 18 && video_property(context, screen.object, "height").number == 17,
        "separate empty and decoded sizes");
    expect(video_property(context, blank.object, "_width").number == 7 && video_property(context, blank.object, "_height").number == 9,
        "empty graphic preserves authored bounds");
    expect(pixel(screen.object, 0, 0) == 0xff0000ffUL && pixel(screen.object, 17, 0) == 0xffffff00UL &&
        pixel(screen.object, 0, 16) == 0xffff0000UL && pixel(screen.object, 17, 16) == 0xff00ff00UL,
        "decode all corner colors and bottom-to-top blocks");
    render_pixel(context, root, 0xff0000ffUL);

    FVM_Value mode, answer;
    fvm_value_number(&mode, 7);
    expect(fvm_object_set(context, screen.object, "deblocking", &mode) == FVM_OK &&
        video_property(context, screen.object, "deblocking").number == 7, "set per-instance deblocking option");
    fvm_value_boolean(&mode, true);
    expect(fvm_object_set(context, screen.object, "smoothing", &mode) == FVM_OK &&
        video_property(context, screen.object, "smoothing").boolean, "change sampling on a realized surface");
    expect(fvm_object_call(context, screen.object, "clear", 0, 0, &answer) == FVM_OK &&
        video_property(context, screen.object, "width").number == 18 && video_property(context, screen.object, "_width").number == 18,
        "clear leaves decoded and authored dimensions intact");
    FVM_Object *data = 0, *symbol = 0;
    expect(fvm_movieclip_video_state(screen.object, data, symbol) &&
        data->properties.find("swf_video_surface") == data->properties.end(), "clear removes displayed pixels");
    render_pixel(context, root, 0);

    const FVM_Value value = fvm_movieclip_storage::object(root);
    unsigned char *wire = 0;
    size_t size = 0;
    FVM_Context *copy_context = 0;
    FVM_Value copy;
    expect(fvm_value_serialize(context, &value, &wire, &size) == FVM_OK &&
        fvm_context_create(runtime, &copy_context) == FVM_OK && fvm_standard_install(copy_context) == FVM_OK &&
        fvm_value_deserialize(copy_context, wire, size, &copy) == FVM_OK, "transport cleared video and prototype");
    fvm_serialized_free(wire);

    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK &&
        fvm_movieclip_advance(copy_context, copy.object, 1) == FVM_OK, "resume video from live and transferred history");
    FVM_Object *copy_screen = video_property(copy_context, copy.object, "screen").object;
    expect(pixel(screen.object, 17, 0) == 0xffff00ffUL && pixel(screen.object, 0, 16) == 0xffff0000UL &&
        pixel(copy_screen, 17, 0) == 0xffff00ffUL && video_property(copy_context, copy_screen, "smoothing").boolean,
        "preserve interframe blocks and transport sampling state");
    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK &&
        pixel(video_property(context, root, "screen").object, 17, 0) == 0xffffff00UL, "rewind decoder at timeline loop");

    malformed();
    replace_prototype(context, klass.object);
    fvm_context_destroy(copy_context);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

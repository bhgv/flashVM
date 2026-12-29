/* Copyright (c) 2026 bhgv
 * EN: Verify SWF 9–43 authored PCM events and a ScreenVideo packet with AVM2 enabled.
 * RU: Проверить авторские события PCM и пакет ScreenVideo в SWF 9–43 с AVM2.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/swf_sound.h"
#include "../src/swf/video.hpp"
#include "zlib.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;

const unsigned int SoundId = 11; /* PCM definition ID. / ID звука PCM. */
const unsigned int VideoId = 12; /* ScreenVideo definition ID. / ID видео ScreenVideo. */
const unsigned int Extent = 16;  /* Solid test image dimensions in pixels. / Размер тестового кадра. */


/* EN: Synthesize one opaque red ScreenVideo block using the regular zlib encoder.
 * RU: Создать красный блок ScreenVideo обычным кодеком zlib. */
bool screen(Bytes &packet)
{
    unsigned char bgr[Extent * Extent * 3] = {0};
    for (size_t i = 2; i < sizeof(bgr); i += 3)
    {
        bgr[i] = 255;
    }
    unsigned char compressed[sizeof(bgr) + 32];
    uLongf count = sizeof(compressed);
    if (compress2(compressed, &count, bgr, sizeof(bgr), Z_DEFAULT_COMPRESSION) != Z_OK)
    {
        return false;
    }
    const unsigned char header[] = {VideoId, 0, 0, 0, 0, Extent, 0, Extent,
        static_cast<unsigned char>(count >> 8), static_cast<unsigned char>(count)};
    packet.insert(packet.end(), header, header + sizeof(header));
    packet.insert(packet.end(), compressed, compressed + count);
    return true;
}


/* EN: Assemble two frames with one ABC script, authored sound start/stop and optional video.
 * RU: Собрать два кадра с одним скриптом ABC, запуском и остановкой звука и необязательным видео. */
Bytes media_movie(bool video, unsigned char version)
{
    const unsigned char header[] = {'F', 'W', 'S', version, 0, 0, 0, 0, 8, 0, 0, 12, 2, 0};
    const unsigned char attributes[] = {8, 0, 0, 0};
    const unsigned char abc[] = {16, 0, 46, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    const unsigned char code[] = {0xd0, 0x30, 0x47};
    const unsigned char sound[] = {SoundId, 0, 0x3e, 2, 0, 0, 0, 0x34, 0x12, 0xfe, 0xff};
    const unsigned char start[] = {SoundId, 0, 0};
    const unsigned char stop[] = {SoundId, 0, 0x20};
    Bytes movie(header, header + sizeof(header));
    Bytes script(5, 0);
    script.insert(script.end(), abc, abc + sizeof(abc));
    body(script, 0, 1, 1, 0, 1, code, sizeof(code));
    tag(movie, 69, attributes, sizeof(attributes));
    tag(movie, 82, &script[0], script.size());
    tag(movie, 14, sound, sizeof(sound));
    tag(movie, 15, start, sizeof(start));
    if (video)
    {
        Bytes packet;
        if (!screen(packet))
        {
            return Bytes();
        }
        const unsigned char stream[] = {VideoId, 0, 1, 0, Extent, 0, Extent, 0, 0, FVM_VIDEO_SCREEN};
        const unsigned char place[] = {0x12, 1, 0, VideoId, 0, 0, 0};
        tag(movie, 60, stream, sizeof(stream));
        tag(movie, 61, &packet[0], packet.size());
        tag(movie, 26, place, sizeof(place));
    }
    tag(movie, 1);
    tag(movie, 15, stop, sizeof(stop));
    tag(movie, 1);
    tag(movie, 0);
    for (unsigned int i = 0; i < 4; ++i)
    {
        movie[4 + i] = static_cast<unsigned char>(movie.size() >> (i * 8));
    }
    return movie;
}


/* EN: Check both event records and exact decoded samples through the host's callback.
 * RU: Проверить оба события и точные отсчёты PCM через обработчик хоста. */
FVM_Result sound_event(FVM_Context *context, FVM_Object *, size_t ordinal, void *target)
{
    unsigned int &count = *static_cast<unsigned int *>(target);
    FVM_SWFSoundEvent event;
    event.struct_size = sizeof(event);
    if (count != ordinal || fvm_swf_sound_event_at(context, ordinal, &event) != FVM_OK ||
        event.frame != count + 1 || event.sound_id != SoundId ||
        ((event.flags & FVM_SWF_SOUND_EVENT_STOP) != 0) != (count == 1))
    {
        return FVM_ERROR;
    }
    short samples[2];
    size_t read = 0;
    if (!count && (fvm_swf_sound_read_pcm(context, SoundId, 0, 2, samples, 2, &read) != FVM_OK ||
        read != 2 || samples[0] != 0x1234 || samples[1] != -2))
    {
        return FVM_ERROR;
    }
    ++count;
    return FVM_OK;
}


/* EN: Check pixels where a decoded video is placed in the root painter order.
 * RU: Сверить пиксели видео, размещённого в порядке отрисовки корня. */
bool pixels(FVM_Context *context, FVM_Object *root)
{
    unsigned char image[Extent * Extent * 4] = {0};
    FVM_RasterSurface surface = {image, Extent, Extent, Extent * 4};
    return fvm_movieclip_render(context, root, &surface) == FVM_OK &&
        image[0] == 255 && !image[1] && !image[2] && image[3] == 255;
}


/* EN: Check the real AVM2 root path, frame playback and machine-code entries.
 * RU: Проверить штатный корень AVM2, проигрывание кадров и машинные входы. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, bool video, unsigned char version)
{
    FVM_Context *context = 0;
    const Bytes image = media_movie(video, version);
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    unsigned int events = 0;
    Trace output;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_set_sound_callback(context, sound_event, &events);
    }
    if (result == FVM_OK)
    {
        result = first_frame(image, output, context);
    }
    const bool first = result == FVM_OK && events == 1 && (!video || pixels(context, output.root));
    if (first)
    {
        result = fvm_movieclip_advance(context, output.root, 1);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = first && result == FVM_OK && events == 2 &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    std::fprintf(passed ? stdout : stderr, "AVM2 media SWF%u mode %d on %s, video %d, status %d, events %u\n",
        unsigned(version), mode, fvm_jit_backend_name(), video, result, events);
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Run PCM on each profile, adding video when a decoder and rasterizer are available.
 * RU: Прогнать PCM в каждом профиле, добавив видео при наличии декодера и растра. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool video = false;
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    video = fvm_video_decoder_has(FVM_VIDEO_SCREEN) != 0;
#endif
    bool passed = true;
    for (unsigned char version = 9; version <= 43 && passed; ++version)
    {
        passed = verify(runtime, FVM_EXECUTION_INTERPRETER, video, version) &&
            verify(runtime, FVM_EXECUTION_JIT, video, version);
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

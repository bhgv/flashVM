/* Copyright (c) 2026 bhgv
 * EN: Drive typed Player 9 publication via independently verified owner transport commands.
 * RU: Проверить типизированную публикацию Player 9 по независимым командам транспорта.
 */
#include "player9_movie.hpp"
#include "../../src/swf/script_sound.h"
#include "../../src/standard/bitmap_state.hpp"
#include "../../src/standard/camera.hpp"
#include "../../src/standard/connection/net_stream.hpp"
#include "flashvm/avm1_camera.h"
#include "flashvm/avm1_microphone.h"
#include "flashvm/avm1_rtmp.h"
#include "flashvm/jit.h"
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <zlib.h>

namespace
{
using namespace avm2_test;
#include "player9_video.inc"
#include "player9_monitor.inc"


/* EN: Track admitted commands and active tickets. No real network or device is used.
 * RU: Учесть принятые команды и действующие билеты без доступа к сети или устройству. */
struct Transport
{
    unsigned long session; /* Application session ticket. */
    unsigned long play;    /* Publication ticket on session. */
    unsigned long incoming; /* Separate live subscription ticket. */
    unsigned int pictures;  /* Number of accepted ScreenVideo pictures. */
    bool backpressure;      /* One changed frame rejected by the host queue. */
    bool retired;           /* Subscription closed after the publication. */
    unsigned int commands; /* Valid metadata, audio, video, stop and close bits. */
    bool invalid;          /* At least one unexpected command was delivered. */
};

const unsigned int Metadata = 1U; /* Received the expected AMF0 notification. */
const unsigned int PCM = 2U;      /* Received the expected two PCM samples. */
const unsigned int Video = 4U;    /* Received the expected ScreenVideo frame. */
const unsigned int Stop = 8U;     /* Retired the publication. */
const unsigned int Close = 16U;   /* Retired the application session. */


/* EN: Check one counted command name against a known endpoint or stream name.
 * RU: Сверить команду известной длины с заданным адресом или именем потока. */
bool named(const FVM_AVM1RTMPRequest &request, const char *name)
{
    return request.size == std::strlen(name) && !std::memcmp(request.name, name, request.size);
}


/* EN: Check a 2×2 ScreenVideo keyframe and inflate its BGR tile independently.
 * RU: Проверить ключевой кадр ScreenVideo 2×2 и независимо распаковать плитку BGR. */
bool picture(const unsigned char *bytes, size_t count, unsigned int index)
{
    if (index == 1)
    {
        const unsigned char repeat[] = {0x23, 0x10, 2, 0x10, 2, 0, 0};
        return count == sizeof(repeat) && !std::memcmp(bytes, repeat, count);
    }
    unsigned char header[] = {0x13, 0x10, 2, 0x10, 2}; /* 32-pixel tile mode, coded 2×2 extent. */
    if (index == 2 || index == 4)
    {
        header[0] = 0x23;
    }
    if (count < 7 || std::memcmp(bytes, header, sizeof(header)) ||
        (static_cast<size_t>(bytes[5]) * 256 + bytes[6]) != count - 7)
    {
        return false;
    }
    unsigned char pixels[12];
    unsigned long size = sizeof(pixels);
    unsigned char expected[] = {88, 56, 24, 88, 56, 24, 88, 56, 24, 88, 56, 24};
    if (index == 2)
    {
        expected[8] = 96;
    }
    if (index == 4)
    {
        const unsigned char raw[] = {90, 60, 30, 90, 60, 30, 90, 60, 30, 90, 60, 30};
        std::memcpy(expected, raw, sizeof(raw));
    }
    return uncompress(pixels, &size, bytes + 7, count - 7) == Z_OK && size == sizeof(expected) &&
        !std::memcmp(pixels, expected, sizeof(expected));
}


/* EN: Verify the exact operation, ticket and payload before acknowledging each command.
 * RU: Проверить операцию, билет и данные перед подтверждением каждой команды. */
bool accept(Transport &host, const FVM_AVM1RTMPRequest &request)
{
    if (request.operation == FVM_AVM1_RTMP_CONNECT && !host.session &&
        request.session && !request.play && named(request, "rtmp://127.0.0.1:1935/app"))
    {
        host.session = request.session;
        return true;
    }
    if (!host.session || request.session != host.session)
    {
        return false;
    }
    if (request.operation == FVM_AVM1_RTMP_PUBLISH_LIVE && !host.play &&
        request.play && named(request, "fixture"))
    {
        host.play = request.play;
        return true;
    }
    if (request.operation == FVM_AVM1_RTMP_CLOSE && !request.play && !(host.commands & Close))
    {
        host.commands |= Close;
        return true;
    }
    if (request.operation == FVM_AVM1_RTMP_PLAY_LIVE && (host.commands & Stop) && !host.incoming &&
        request.play && request.play != host.play && named(request, "incoming"))
    {
        host.incoming = request.play;
        return true;
    }
    if (request.operation == FVM_AVM1_RTMP_STOP && host.incoming && request.play == host.incoming && !host.retired)
    {
        host.retired = true;
        return true;
    }
    if (!host.play || request.play != host.play)
    {
        return false;
    }
    if (request.operation == FVM_AVM1_RTMP_STOP && !(host.commands & Stop))
    {
        host.commands |= Stop;
        return true;
    }
    if (request.operation == FVM_AVM1_RTMP_STOP_AUDIO)
    {
        return true;
    }
    if (request.size < 4 || !request.name)
    {
        return false;
    }
    const unsigned char *bytes = reinterpret_cast<const unsigned char *>(request.name) + 4;
    const size_t count = request.size - 4;
    const unsigned char data[] = {2, 0, 7, 'f', 'i', 'x', 't', 'u', 'r', 'e', 0, 0x40, 0x31, 0, 0, 0, 0, 0, 0};
    const unsigned char audio[] = {0x3a, 0, 0x20, 0, 0xe0};
    if (request.operation == FVM_AVM1_RTMP_SEND_DATA && !(host.commands & Metadata) &&
        count == sizeof(data) && !std::memcmp(bytes, data, count))
    {
        host.commands |= Metadata;
        return true;
    }
    if (request.operation == FVM_AVM1_RTMP_SEND_AUDIO && !(host.commands & PCM) &&
        count == sizeof(audio) && !std::memcmp(bytes, audio, count))
    {
        host.commands |= PCM;
        return true;
    }
    if (request.operation == FVM_AVM1_RTMP_SEND_VIDEO && host.pictures < 5 && picture(bytes, count, host.pictures))
    {
        ++host.pictures;
        host.commands |= Video;
        return true;
    }
    return false;
}


/* EN: Record malformed or duplicate delivery even when transport errors are asynchronous.
 * RU: Записать неверную или повторную доставку даже при асинхронных ошибках транспорта. */
FVM_Result transport(const FVM_AVM1RTMPRequest *request, void *userdata)
{
    Transport &host = *static_cast<Transport *>(userdata);
    if (request->operation == FVM_AVM1_RTMP_SEND_VIDEO && host.pictures == 1 && !host.backpressure &&
        request->session == host.session && request->play == host.play && request->size > 4 &&
        picture(reinterpret_cast<const unsigned char *>(request->name) + 4, request->size - 4, 2))
    {
        host.backpressure = true;
        return FVM_UNSUPPORTED;
    }
    if (!accept(host, *request))
    {
        host.invalid = true;
        std::fprintf(stderr, "Unexpected RTMP operation %u with %lu bytes\n", request->operation,
                     static_cast<unsigned long>(request->size));
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}


/* [GC:] EN: Inspect the attached Video's actual RGBA surface even on targets without AGG.
 * RU: Сверить RGBA на поверхности присоединённого Video и на платформах без AGG. */
bool preview(FVM_Context *context, unsigned int index)
{
    using namespace fvm_movieclip_storage;
    fvm_camera::State *camera = fvm_camera::state(context, context->avm1_camera);
    if (!camera || camera->targets->indexed.size() != 1)
    {
        return false;
    }
    FVM_Object *data = 0, *surface = 0;
    if (state(camera->targets->indexed.begin()->second.object, data) != FVM_OK ||
        private_object(data, "swf_video_surface", surface) != FVM_OK)
    {
        return false;
    }
    const FVM_BitmapState *image = fvm_bitmap_pixels(surface);
    const unsigned char expected[][4] = {
        {24, 56, 88, 255}, {24, 56, 88, 255}, {96, 56, 88, 255},
        {24, 56, 88, 255}, {30, 60, 90, 255}, {63, 60, 90, 255}
    };
    return image && image->pixels.size() == 16 && !std::memcmp(image->pixels.begin(), expected[index], 4);
}


/* EN: Supply timed audio, then compressed and raw previews through the capture APIs.
 * RU: Подать PCM, затем сжатые и исходные кадры через штатные API захвата. */
FVM_Result feed(Movie &movie, Monitor &monitor)
{
    FVM_Context *context = movie.context;
    unsigned int rate = 0;
    FVM_Result result = fvm_avm1_microphone_rate(context, &rate);
    if (result != FVM_OK || rate != FVM_AVM1_MICROPHONE_MEDIUM_HZ)
    {
        return FVM_ERROR;
    }
    const short pcm[] = {8192, -8192};
    FVM_MediaFrame frame = {};
    frame.kind = FVM_MEDIA_AUDIO;
    frame.data = reinterpret_cast<const unsigned char *>(pcm);
    frame.size = sizeof(pcm);
    frame.sample_rate = rate;
    frame.channels = 1;
    frame.samples = 2;
    frame.seconds = fvm_net::clock() / 1000.0 + 0.01;
    frame.has_timestamp = 1;
    result = fvm_avm1_microphone_frame(context, &frame);
    if (result == FVM_OK)
    {
        result = check_sample(monitor, 4096, 1024);
    }
    if (result == FVM_OK)
    {
        unsigned char rgba[] = {30, 60, 90, 255, 30, 60, 90, 255, 30, 60, 90, 255, 30, 60, 90, 255};
        frame.kind = FVM_MEDIA_VIDEO;
        frame.data = rgba;
        frame.size = sizeof(rgba);
        frame.width = 2;
        frame.height = 2;
        frame.stride = 8;
        for (unsigned int i = 0; i < 6 && result == FVM_OK; ++i)
        {
            if (i == 1)
            {
                rgba[0] = 99;
                if (fvm_avm1_camera_frame(context, &frame) != FVM_OK || !preview(context, 0))
                {
                    std::fprintf(stderr, "Rejected packet changed the camera reference\n");
                    return FVM_ERROR;
                }
            }
            if (i == 4)
            {
                result = movie.advance();
            }
            rgba[0] = i == 2 ? 99 : i == 5 ? 63 : 30;
            if (result == FVM_OK)
            {
                result = fvm_avm1_camera_frame(context, &frame);
                if (result == FVM_OK && !preview(context, i))
                {
                    std::fprintf(stderr, "Invalid local Video frame %u\n", i);
                    return FVM_ERROR;
                }
            }
        }
    }
    if (result == FVM_OK)
    {
        FVM_NetStreamState *stream = context->net_streams;
        if (!stream || stream->sent_pixels.empty() || fvm_avm1_camera_frame(context, 0) != FVM_OK ||
            !stream->sent_pixels.empty() || stream->video_due || stream->sent_frames)
        {
            std::fprintf(stderr, "Camera mute did not discard the reference frame\n");
            return FVM_ERROR;
        }
    }
    return result;
}


/* EN: Open, publish, capture and close in one engine without issuing network operations.
 * RU: Открыть, опубликовать, передать захват и закрыть в одном движке без сетевых операций. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    Transport host = {};
    Monitor monitor;
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, "publication.swf");
    if (result == FVM_OK)
    {
        const FVM_SWFSoundMixerConfig config = {sizeof(config), FVM_AVM1_MICROPHONE_MEDIUM_HZ,
                                                2, 1, FVM_SWF_SOUND_MIXER_CONVERT};
        result = fvm_swf_sound_mixer_create_configured(&config, &monitor.mixer);
    }
    if (result == FVM_OK)
    {
        result = fvm_script_sound_set_streaming_callback(movie.context, monitor_audio, &monitor);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_rtmp_transport(movie.context, transport, &host);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_enable_local_rtmp(movie.context, movie.output.root);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_camera_source(movie.context, "Fixture Video");
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_microphone_source(movie.context, "Fixture PCM");
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_rtmp_update(movie.context, host.session, 0, FVM_AVM1_RTMP_OPENED, 0, 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_rtmp_update(movie.context, host.session, host.play, FVM_AVM1_RTMP_PUBLISH_STARTED, 0, 0);
    }
    if (result == FVM_OK)
    {
        result = feed(movie, monitor);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK)
    {
        result = monitor_only(movie.context, monitor);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_rtmp_update(movie.context, host.session, host.incoming,
            FVM_AVM1_RTMP_DATA, VideoFile, sizeof(VideoFile));
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK)
    {
        unsigned int rate = 0;
        if (monitor.commands != 4 || fvm_avm1_microphone_rate(movie.context, &rate) != FVM_OK || rate)
        {
            std::fprintf(stderr, "Unexpected monitor state after disable\n");
            return false;
        }
        result = fvm_avm1_microphone_frame(movie.context, 0);
    }
    const char *const expected[] = {"session NetConnection.Connect.Success true",
        "monitor default 1", "monitor mix 0.5 0.25",
        "defaults 16384 0 15 false", "encoding 0 50 3 true", "publication NetStream.Publish.Start true",
        "microphone status Microphone.Unmuted false", "activity true true 25",
        "raw false 1 100", "live 2", "buffered 0", "closed 0", "session NetConnection.Connect.Closed false",
        "microphone status Microphone.Muted true", "activity false true -1"};
    const bool success = movie.match(mode, expected, sizeof(expected) / sizeof(*expected), result);
    if (host.invalid || !host.backpressure || host.pictures != 5 || !host.retired || host.commands != (Metadata | PCM | Video | Stop | Close))
    {
        std::fprintf(stderr, "RTMP transport command bits %u; rejected %d\n", host.commands, host.invalid);
        return false;
    }
    return success && fvm_avm1_rtmp_update(movie.context, host.session, host.play,
        FVM_AVM1_RTMP_PUBLISH_STARTED, 0, 0) == FVM_NOT_FOUND;
}
}


/* EN: Run the selected source-built variant in both VM engines.
 * RU: Запустить выбранную сборку исходника в обоих движках VM. */
int main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[1], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes image(start, (std::istreambuf_iterator<char>()));
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!input || image.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image);
    const bool compiled = !fvm_jit_available() || verify(runtime, FVM_EXECUTION_JIT, image);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}

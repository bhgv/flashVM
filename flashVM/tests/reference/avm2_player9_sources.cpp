/* Copyright (c) 2026 bhgv
 * EN: Drive typed Player 9 channels and capture from independent owner inputs.
 * RU: Проверить каналы и захват Player 9 независимыми данными от владельца.
 */
#include "player9_movie.hpp"
#include "flashvm/avm1_camera.h"
#include "flashvm/avm1_connections.h"
#include "flashvm/avm1_data.h"
#include "flashvm/avm1_microphone.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../../ports/thread_port.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Run the same script from two independent source domains and route both receipts.
 * RU: Выполнить сценарий из двух независимых доменов и доставить оба вида ответа. */
bool local(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, bool secure)
{
    Movie recipient, sender;
    FVM_Result result = recipient.load(runtime, mode, image, "https://receiver.test/fixture.swf?label=ready%20again");
    if (result == FVM_OK)
    {
        result = recipient.advance();
    }
    if (result == FVM_OK)
    {
        result = sender.load(runtime, mode, image, secure ? "https://sender.test/fixture.swf" :
                             "http://sender.test/fixture.swf");
    }
    if (result == FVM_OK)
    {
        result = sender.advance();
    }
    if (result == FVM_OK)
    {
        result = sender.poll();
    }
    if (result == FVM_OK)
    {
        result = recipient.poll();
    }
    if (result == FVM_OK)
    {
        result = sender.poll();
    }
    const char *const received[] = {"params ready again", "client true", "client true", "client true", "client true",
        "called secure 14 _player9_secure", "called insecure 15 _player9_any"};
    const char *const insecure[] = {"params ready again", "client true", "client true", "client true", "client true",
        "called insecure 15 _player9_any"};
    const char *const receipts[] = {"sender sender.test true", "receipt 1 error true",
        "receipt 2 error true", secure ? "receipt 3 status true" : "receipt 3 error true", "receipt 4 status true"};
    const bool incoming = recipient.match(mode, secure ? received : insecure, secure ? 7 : 6, result);
    return sender.match(mode, receipts, 5, result) && incoming;
}


/* EN: Check a pixel from the native Video surface, including its removal.
 * RU: Сверить пиксель нативной поверхности Video и её очистку. */
bool pixel(Movie &movie, bool solid)
{
    unsigned char rgba[4 * 4 * 4] = {0};
    FVM_RasterSurface target = {rgba, 4, 4, 4 * 4};
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    const unsigned char expected[] = {40, 100, 180, 255};
    return fvm_movieclip_render_view(movie.context, movie.output.root, &target, &view) == FVM_OK &&
        (solid ? !std::memcmp(rgba, expected, sizeof(expected)) : rgba[3] == 0);
}


/* EN: Deliver three timed frames, read the requested mode and verify clear/detach visually.
 * RU: Доставить три кадра с метками времени, считать запрос режима и сверить очистку и отвязку. */
bool devices(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, "devices.swf");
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
    FVM_AVM1CameraMode requested = {};
    requested.struct_size = sizeof(requested);
    if (result == FVM_OK)
    {
        result = fvm_avm1_camera_take_mode(movie.context, &requested);
    }
    if (result == FVM_OK && (requested.width != 8 || requested.height != 6 ||
                            requested.fps != 25 || requested.favor_area))
    {
        result = FVM_ERROR;
    }
    const unsigned char rgba[] = {40, 100, 180, 255, 40, 100, 180, 255,
                                  40, 100, 180, 255, 40, 100, 180, 255,
                                  40, 100, 180, 255, 40, 100, 180, 255};
    FVM_MediaFrame frame = {};
    frame.kind = FVM_MEDIA_VIDEO;
    frame.data = rgba;
    frame.size = sizeof(rgba);
    frame.width = 2;
    frame.height = 3;
    frame.stride = 8;
    frame.seconds = 1;
    frame.has_timestamp = 1;
    if (result == FVM_OK)
    {
        result = fvm_avm1_camera_frame(movie.context, &frame);
    }
    frame.seconds = 1.04;
    if (result == FVM_OK)
    {
        result = fvm_avm1_camera_frame(movie.context, &frame);
    }
    if (result == FVM_OK)
    {
        result = pixel(movie, true) ? movie.advance() : FVM_ERROR;
    }
    if (result == FVM_OK)
    {
        result = pixel(movie, false) ? FVM_OK : FVM_ERROR;
    }
    frame.seconds = 1.08;
    if (result == FVM_OK)
    {
        result = fvm_avm1_camera_frame(movie.context, &frame);
    }
    if (result == FVM_OK)
    {
        result = pixel(movie, true) ? movie.advance() : FVM_ERROR;
    }
    if (result == FVM_OK)
    {
        result = pixel(movie, false) ? fvm_avm1_camera_frame(movie.context, 0) : FVM_ERROR;
    }
    const char *const expected[] = {"camera true true Fixture Video 0 true 0",
        "mic true true Fixture PCM 0 true -1", "settings 25 72 22 37 875",
        "capture Camera.Unmuted true false 2 3 2 3", "capture rate 25",
        "detached false", "capture Camera.Muted true true 2 3 2 3"};
    return movie.match(mode, expected, sizeof(expected) / sizeof(*expected), result);
}


/* EN: Fixed ScreenVideo FLV with one AMF0 property and red, green and blue
 * keyframes at 0, 1000 and 2000 ms. Source colors are independent of FlashVM.
 * RU: Заданный FLV ScreenVideo с полем AMF0 и красным, зелёным и синим
 * ключевыми кадрами в 0, 1000 и 2000 мс. Цвета заданы независимо от FlashVM. */
const unsigned char VideoFile[] = {
    0x46, 0x4c, 0x56, 0x01, 0x01, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00,
    0x00, 0x12, 0x00, 0x00, 0x26, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x02, 0x00, 0x0a, 0x6f, 0x6e, 0x4d, 0x65, 0x74, 0x61, 0x44, 0x61, 0x74,
    0x61, 0x08, 0x00, 0x00, 0x00, 0x01, 0x00, 0x05, 0x74, 0x69, 0x74, 0x6c,
    0x65, 0x02, 0x00, 0x07, 0x66, 0x69, 0x78, 0x74, 0x75, 0x72, 0x65, 0x00,
    0x00, 0x09, 0x00, 0x00, 0x00, 0x31, 0x09, 0x00, 0x00, 0x12, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x13, 0x00, 0x01, 0x00, 0x01, 0x00, 0x0b,
    0x78, 0x9c, 0x63, 0x60, 0x78, 0x03, 0x00, 0x00, 0xef, 0x00, 0xed, 0x00,
    0x00, 0x00, 0x1d, 0x09, 0x00, 0x00, 0x12, 0x00, 0x03, 0xe8, 0x00, 0x00,
    0x00, 0x00, 0x13, 0x00, 0x01, 0x00, 0x01, 0x00, 0x0b, 0x78, 0x9c, 0x63,
    0xd8, 0xc3, 0x00, 0x00, 0x01, 0x7b, 0x00, 0xbd, 0x00, 0x00, 0x00, 0x1d,
    0x09, 0x00, 0x00, 0x12, 0x00, 0x07, 0xd0, 0x00, 0x00, 0x00, 0x00, 0x13,
    0x00, 0x01, 0x00, 0x01, 0x00, 0x0b, 0x78, 0x9c, 0x5b, 0xcb, 0xc0, 0x00,
    0x00, 0x02, 0x0a, 0x00, 0xae, 0x00, 0x00, 0x00, 0x1d
};
const size_t InitialVideoBytes = 99; /* End of the initial keyframe's complete FLV tag. */


/* EN: Borrow one data request through its owner-pinned ticket.
 * RU: Заимствовать запрос данных через удерживаемый владельцем билет. */
struct Request
{
    FVM_Object *target;    /* Retained by the VM until completion or cancel. */
    unsigned long serial; /* Ticket returned by the regular GET queue. */
};


/* EN: Record the independently validated owner GET, returning before any bytes arrive.
 * RU: Записать проверенный GET владельца и вернуться до доставки байтов. */
FVM_Result acquire_video(FVM_Context *, FVM_Object *target, const FVM_AVM1DataRequestInfo *info,
                         unsigned long serial, void *userdata)
{
    Request &request = *static_cast<Request *>(userdata);
    const char name[] = "fixture.flv";
    if (request.serial || !serial || info->method != FVM_AVM1_DATA_GET ||
        !(info->flags & FVM_AVM1_DATA_STREAM_BODY) || info->url_size != sizeof(name) - 1 ||
        std::memcmp(info->url, name, sizeof(name) - 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    request.target = target;
    request.serial = serial;
    return FVM_OK;
}


/* EN: Feed a first chunk then the completed file. Let the guest seek, pause and
 * resume through real clock samples and confirm that the attached Video clears.
 * RU: Передать первую часть, затем весь файл. Проверить паузу, перемотку и
 * продолжение по настоящим часам и очистку присоединённого Video. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    Movie movie;
    Request request = {};
    FVM_Result result = movie.load(runtime, mode, image, "stream.swf");
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_data_request_ex(movie.context, acquire_video, &request);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK)
    {
        result = request.serial ? fvm_avm1_data_update(movie.context, request.target, request.serial,
            FVM_AVM1_DATA_CHUNK, VideoFile, InitialVideoBytes) : FVM_ERROR;
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_data_update(movie.context, request.target, request.serial,
            FVM_AVM1_DATA_COMPLETE, VideoFile, sizeof(VideoFile));
    }
    const char *const expected[] = {"connection status NetConnection.Connect.Success true true",
        "default client true", "queued stream true 0 0", "stream start true 3 99 0", "metadata fixture",
        "complete 165 165 true 1", "seek true 0", "paused true 1", "toggle advanced true",
        "held true", "resumed true", "connection status NetConnection.Connect.Closed true false"};
    for (unsigned int attempt = 0; result == FVM_OK && movie.output.lines.size() < sizeof(expected) / sizeof(*expected) &&
         attempt < 40; ++attempt)
    {
        fvm_port_thread_sleep_us(2000);
        result = movie.poll();
        if (result == FVM_OK)
        {
            result = movie.advance();
        }
    }
    return movie.match(mode, expected, sizeof(expected) / sizeof(*expected), result) && pixel(movie, false);
}


/* EN: Match an independently encoded packet, including its must-understand header.
 * RU: Сверить независимо закодированный пакет, включая обязательный заголовок. */
FVM_Result acquire_rpc(FVM_Context *context, FVM_Object *target, const FVM_AVM1DataRequestInfo *info,
                       unsigned long serial, void *userdata)
{
    Request &request = *static_cast<Request *>(userdata);
    const unsigned char expected[] = {
        0, 0, 0, 1, 0, 7, 'f', 'i', 'x', 't', 'u', 'r', 'e', 1, 0, 0, 0, 6, 2, 0, 3, 't', 'a', 'g',
        0, 1, 0, 4, 'e', 'c', 'h', 'o', 0, 2, '/', '1', 0, 0, 0, 20, 10, 0, 0, 0, 2,
        0, 0x40, 0x1c, 0, 0, 0, 0, 0, 0, 2, 0, 3, 'a', 's', 'k'
    }; /* Envelope, required string header and strict array of Number and String. */
    const char endpoint[] = "http://gateway.test/echo";
    if (request.serial || !serial || info->method != FVM_AVM1_DATA_POST ||
        info->url_size != sizeof(endpoint) - 1 || std::memcmp(info->url, endpoint, sizeof(endpoint) - 1) ||
        info->header_count != 1 || std::strcmp(info->headers[0].name, "Content-Type") ||
        std::strcmp(info->headers[0].value, "application/x-amf") || info->body_size != sizeof(expected) ||
        std::memcmp(info->body, expected, sizeof(expected)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result result = fvm_gc_pin(context, target);
    if (result == FVM_OK)
    {
        request.target = target;
        request.serial = serial;
    }
    return result;
}


/* EN: Drive an HTTP-style POST with a counted AMF reply entirely through the owner sink.
 * RU: Выполнить HTTP-подобный POST с ответом AMF известной длины через службу владельца. */
bool remoting(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    Movie movie;
    Request request = {};
    FVM_Result result = movie.load(runtime, mode, image, "http://gateway.test/fixture.swf");
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_data_request_ex(movie.context, acquire_rpc, &request);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK && !request.serial)
    {
        result = movie.poll();
    }
    const unsigned char reply[] = {0, 0, 0, 0, 0, 1, 0, 11, '/', '1', '/', 'o', 'n', 'R', 'e', 's', 'u', 'l', 't',
        0, 0, 0, 0, 0, 11, 2, 0, 8, 'r', 'e', 't', 'u', 'r', 'n', 'e', 'd'};
    if (result == FVM_OK)
    {
        result = request.serial ? fvm_avm1_data_update(movie.context, request.target, request.serial,
            FVM_AVM1_DATA_COMPLETE, reply, sizeof(reply)) : FVM_ERROR;
    }
    if (request.target)
    {
        fvm_gc_unpin(movie.context, request.target);
    }
    const char *const expected[] = {"rpc queued http://gateway.test/echo", "rpc result returned", "rpc closed true"};
    return movie.match(mode, expected, sizeof(expected) / sizeof(*expected), result);
}


/* EN: Assign a foreign source to one already placed child and verify the host-independent hit filter.
 * RU: Назначить другой источник одному помещённому потомку и проверить фильтр попаданий. */
bool foreign_hit(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, "https://same.test/fixture.swf?origin=foreign");
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    FVM_Value plate, front;
    if (result == FVM_OK)
    {
        result = fvm_object_get(movie.context, movie.output.root, "plate", &plate);
    }
    if (result == FVM_OK)
    {
        result = plate.type == FVM_VALUE_OBJECT ? fvm_object_get(movie.context, plate.object, "front", &front) :
            FVM_INVALID_ARGUMENT;
    }
    const char source[] = "https://foreign.test/fixture.swf";
    if (result == FVM_OK)
    {
        result = front.type == FVM_VALUE_OBJECT ? fvm_movieclip_set_source(movie.context, front.object, source,
                                                                          sizeof(source) - 1) : FVM_INVALID_ARGUMENT;
    }
    movie.output.lines.clear();
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    const char *const expected[] = {"origin hits 1 true"};
    return movie.match(mode, expected, 1, result);
}
}


/* EN: Load the selected Flex variant and drive both VM modes.
 * RU: Загрузить выбранную сборку Flex и проверить оба режима VM. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> begin(input);
    const Bytes data(begin, (std::istreambuf_iterator<char>()));
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!input || data.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool capture = std::strcmp(argv[1], "--devices") == 0;
    const bool streamed = std::strcmp(argv[1], "--stream") == 0;
    const bool rpc = std::strcmp(argv[1], "--rpc") == 0;
    const bool scene = std::strcmp(argv[1], "--scene") == 0;
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < (fvm_jit_available() ? 2U : 1U); ++i)
    {
        const bool mode_ok = capture ? devices(runtime, modes[i], data) : streamed ? playback(runtime, modes[i], data) :
            rpc ? remoting(runtime, modes[i], data) : scene ? foreign_hit(runtime, modes[i], data) :
            local(runtime, modes[i], data, false) && local(runtime, modes[i], data, true);
        passed = passed && mode_ok;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

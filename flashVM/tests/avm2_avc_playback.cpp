/* Copyright (c) 2026 bhgv
 * EN: Drive the source-built AVM2 movie through the existing progressive data C API.
 * RU: Запустить AVM2-ролик из исходников через существующий C API прогрессивных данных.
 */
#include "avm2_fixture.hpp"
#include "flv_avc_fixture.hpp"
#include "flashvm/avm1_data.h"
#include "flashvm/avm1_connections.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/stage_video.h"
#include "../src/standard/connection/net_stream.hpp"
#include <cstdio>

namespace
{
using namespace flv_avc_test;
double Clock = 1000; /* Independent milliseconds for the owner. / Время владельца в мс. */

struct Source
{
    FVM_Object *stream;     /* Borrowed pinned request destination. / Цель запроса. */
    unsigned long serial;  /* Exact accepted request serial. / Номер запроса. */
    unsigned int requests; /* Expected to be one. / Ожидается один запрос. */

    Source() : stream(0), serial(0), requests(0)
    {
    }
};


/* [GC:] EN: Accept the one original local fixture; deliver its bytes later on the owner.
 * RU: Принять один локальный источник; передать байты позже из потока владельца. */
FVM_Result acquire(FVM_Context *, FVM_Object *object, const FVM_AVM1DataRequestInfo *info,
                   unsigned long serial, void *userdata)
{
    Source &source = *static_cast<Source *>(userdata);
    if (++source.requests != 1 || info->method != FVM_AVM1_DATA_GET ||
        !(info->flags & FVM_AVM1_DATA_STREAM_BODY) || info->url_size != 8 ||
        std::memcmp(info->url, "clip.flv", 8))
    {
        return FVM_INVALID_ARGUMENT;
    }
    source.stream = object;
    source.serial = serial;
    return FVM_OK;
}


/* EN: Capture exact script trace strings without changing the owner clock.
 * RU: Сохранить точные строки trace, не меняя часы владельца. */
FVM_Result trace(FVM_Context *, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *, void *data)
{
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    avm2_test::Trace &output = *static_cast<avm2_test::Trace *>(data);
    output.lines.push_back(std::string(args[0].string, fvm_value_string_size(args)));
    return FVM_OK;
}


/* EN: Advance the existing owner poll; only the port clock is replaced in the test.
 * RU: Продвинуть штатный опрос владельца; подменены только часы порта. */
bool tick(FVM_Context *context, unsigned int milliseconds)
{
    Clock += milliseconds;
    return fvm_avm1_poll_connections(context, 0) == FVM_OK;
}


/* EN: Read the actual rendered surface, not the decoder's internal counters.
 * RU: Прочитать реально отрисованную поверхность, а не только счётчики декодера. */
bool picture(FVM_Context *context, FVM_Object *root)
{
    const unsigned int extent_x = 320, extent_y = 240;
    Bytes image(extent_x * extent_y * 4, 0);
    FVM_RasterSurface surface = {&image[0], extent_x, extent_y, extent_x * 4};
    return fvm_movieclip_render(context, root, &surface) == FVM_OK &&
        color(&image[(extent_x * (Height / 2) + Width / 2) * 4], FrameCount - 1);
}


/* EN: Verify one actual script engine, with a stalled transfer and later EOF.
 * RU: Проверить один реальный движок, с остановкой загрузки и последующим EOF. */
bool play(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film, const Bytes &file,
          size_t split, const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    Source source;
    avm2_test::Trace output;
    output.image = &film;
    output.root = 0;
    Clock = 1000;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP10_1) == FVM_OK &&
        fvm_execution_set_mode(context, engine, 0) == FVM_OK &&
        fvm_avm1_set_data_request_ex(context, acquire, &source) == FVM_OK &&
        fvm_load_memory(context, &film[0], film.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root(context, &output.root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, trace, &output, 0) == FVM_OK &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_OK &&
        source.requests == 1 && source.stream && output.lines.size() == 1 &&
        fvm_stage_video_configure(context, 2) == FVM_OK &&
        fvm_stage_video_attach(context, 0, source.stream) == FVM_OK &&
        fvm_stage_video_attach(context, 1, source.stream) == FVM_OK &&
        fvm_avm1_data_update(context, source.stream, source.serial, FVM_AVM1_DATA_CHUNK, &file[0], split) == FVM_OK;
    FVM_NetStreamState *native = ok ? fvm_net::state(context, source.stream) : 0;
    ok = ok && native && !native->source_complete && output.lines.size() == 2;
    for (unsigned int i = 0; ok && i < 16; ++i)
    {
        ok = tick(context, Period);
    }
    // EN: The pending source must not look complete while the clock is stalled.
    // RU: При остановке часов незавершённый источник не должен быть законченным.
    ok = ok && output.lines.size() == 2 && native->time == native->media.end_time(false) &&
        native->media.decoded_frames > 0 && !native->media.pixels.empty() &&
        native->buffering == FVM_NET_BUFFER_STARVED && fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_avm1_data_update(context, source.stream, source.serial, FVM_AVM1_DATA_COMPLETE, &file[0], file.size()) == FVM_OK;
    for (unsigned int i = 0; ok && i < 24; ++i)
    {
        ok = tick(context, Period);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    ok = ok && native->source_complete && native->media.playback_complete() &&
        native->media.decoded_frames == FrameCount && picture(context, output.root) &&
        output.lines == expected && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (engine == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
    /* EN: Confirm the same decoded final frame through independent host planes.
     * RU: Сверить тот же последний декодированный кадр через плоскости хоста. */
    FVM_StageVideoInfo plane;
    plane.struct_size = sizeof(plane);
    Bytes rgba(Width * Height * 4U, 0);
    for (unsigned int i = 0; ok && i < 2; ++i)
    {
        ok = fvm_stage_video_info(context, i, &plane) == FVM_OK && plane.attached &&
            plane.frame_status == FVM_OK && plane.video_width == Width && plane.video_height == Height &&
            plane.frame_bytes == rgba.size() &&
            fvm_stage_video_copy(context, i, plane.revision, &rgba[0], rgba.size()) == FVM_OK &&
            color(&rgba[(Width * (Height / 2) + Width / 2) * 4U], FrameCount - 1) &&
            native->media.pixels.size() == rgba.size() &&
            !std::memcmp(&rgba[0], native->media.pixels.begin(), rgba.size());
    }
    if (ok)
    {
        std::printf("PASS AVC StageVideo planes mode %d, copied final RGBA after GC\n", engine);
        std::printf("PASS AVM2 AVC mode %d native=%lu fallback=%lu decoded=%lu\n", engine,
            static_cast<unsigned long>(stats.native_entries), static_cast<unsigned long>(stats.fallbacks),
            native->media.decoded_frames);
    }
    else
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
        if (native)
        {
            std::fprintf(stderr, "AVC time=%f end=%f frames=%lu decoded=%lu buffering=%d complete=%d\n",
                native->time, native->media.end_time(native->source_complete),
                static_cast<unsigned long>(native->media.frames.size()), native->media.decoded_frames,
                native->buffering, native->source_complete);
        }
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Supply deterministic milliseconds through the standard monotonic port contract.
 * RU: Предоставить детерминированное время через обычный порт монотонных часов. */
extern "C" int fvm_port_monotonic_ms(double *out)
{
    if (!out)
    {
        return 0;
    }
    *out = Clock;
    return 1;
}


/* EN: Run the ASC-generated document with the independently generated local AVC source.
 * RU: Запустить документ ASC с независимо созданным локальным AVC-источником. */
int main(int argc, char **argv)
{
    if (argc != 5 || std::strcmp(argv[1], "--reference") || std::strcmp(argv[4], "1"))
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    const Bytes film = read_fixture(argv[2]);
    const Bytes file = read_fixture(std::getenv("FVM_AVC_FIXTURE"));
    const char *boundary = std::getenv("FVM_AVC_FIRST_CHUNK");
    const size_t split = boundary ? static_cast<size_t>(std::strtoul(boundary, 0, 10)) : 0;
    std::ifstream input(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(input, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || film[3] != 10 || !split || split >= file.size() || expected.size() != 3 ||
        !fvm_jit_available() ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool ok = play(runtime, FVM_EXECUTION_INTERPRETER, film, file, split, expected) &&
        play(runtime, FVM_EXECUTION_JIT, film, file, split, expected);
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

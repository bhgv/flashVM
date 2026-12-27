/* Copyright (c) 2026 bhgv
 * EN: Verify real ASC StageVideo bindings against the same owner C plane API.
 * RU: Проверить реальные привязки ASC StageVideo через общий C API плоскостей.
 */
#include "avm2_fixture.hpp"
#include "../src/core/runtime.hpp"
#include "stage_video_screen_fixture.hpp"
#include "flashvm/avm1_data.h"
#include "flashvm/avm1_camera.h"
#include "flashvm/avm1_connections.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage_video.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
double Clock = 1000.0; /* EN: Deterministic owner time in ms. RU: Время владельца в мс. */


struct Source
{
    FVM_Object *stream; /* EN: Pinned while bound. RU: Удерживается при привязке. */
    unsigned long serial; /* EN: Exact request ticket. RU: Номер запроса. */
};


/* EN: Accept only the fixture URL and copy its request identity.
 * RU: Принять только URL примера и скопировать идентификатор запроса. */
FVM_Result acquire(FVM_Context *, FVM_Object *stream, const FVM_AVM1DataRequestInfo *info,
                   unsigned long serial, void *userdata)
{
    Source &source = *static_cast<Source *>(userdata);
    if (source.stream || info->method != FVM_AVM1_DATA_GET ||
        !(info->flags & FVM_AVM1_DATA_STREAM_BODY) || info->url_size != 8 ||
        std::memcmp(info->url, "clip.flv", 8))
    {
        return FVM_INVALID_ARGUMENT;
    }
    source.stream = stream;
    source.serial = serial;
    return FVM_OK;
}


/* EN: Deliver an original compressed red frame and verify the AS3-bound
 * plane's native snapshot and actual CPU raster placement.
 * RU: Доставить собственный сжатый красный кадр и проверить нативный
 * снимок плоскости AS3 и фактическое размещение в CPU-растре. */
bool decoded(FVM_Context *context, const Source &source)
{
    Bytes flv;
    stage_video_fixture::header(flv);
    FVM_StageVideoInfo info;
    info.struct_size = sizeof(info);
    unsigned char rgba[4] = {0, 0, 0, 0};
    unsigned char target[64 * 64 * 4] = {0};
    FVM_RasterSurface surface = {target, 64, 64, 64 * 4};
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    return source.stream && source.serial && stage_video_fixture::frame(flv, 255, 0, 0, 100) &&
        fvm_avm1_data_update(context, source.stream, source.serial, FVM_AVM1_DATA_CHUNK,
                            &flv[0], flv.size()) == FVM_OK &&
        fvm_avm1_poll_connections(context, 0) == FVM_OK &&
        fvm_stage_video_info(context, 0, &info) == FVM_OK && info.attached &&
        info.frame_status == FVM_OK && info.video_width == 1 && info.video_height == 1 &&
        fvm_stage_video_copy(context, 0, info.revision, rgba, sizeof(rgba)) == FVM_OK &&
        rgba[0] == 255 && rgba[1] == 0 && rgba[2] == 0 && rgba[3] == 255 &&
        fvm_stage_video_composite(context, &surface, &view) == FVM_OK &&
        target[(4 * 64 + 3) * 4] == 255 && target[(4 * 64 + 3) * 4 + 3] == 255 &&
        target[(4 * 64 + 2) * 4 + 3] == 0;
}


/* EN: Publish a padded synthetic capture; overwrite caller storage after acceptance.
 * RU: Опубликовать синтетический кадр с padding и перезаписать память вызывающего. */
bool camera_picture(FVM_Context *context)
{
    unsigned char rgba[] = {255, 0, 0, 255, 0, 255, 0, 255, 42, 42, 42, 42,
                            0, 0, 255, 255, 255, 255, 255, 255, 42, 42, 42, 42};
    FVM_MediaFrame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.kind = FVM_MEDIA_VIDEO;
    frame.data = rgba;
    frame.size = sizeof(rgba);
    frame.width = frame.height = 2;
    frame.stride = 12;
    const FVM_Result result = fvm_avm1_camera_frame(context, &frame);
    std::memset(rgba, 0, sizeof(rgba));
    return result == FVM_OK;
}


/* EN: Confirm tight raw RGBA and actual raster output, not merely guest properties.
 * RU: Проверить плотный RGBA и реальный вывод, а не только свойства гостя. */
bool camera_snapshot(FVM_Context *context)
{
    const unsigned char expected[] = {255, 0, 0, 255, 0, 255, 0, 255,
                                      0, 0, 255, 255, 255, 255, 255, 255};
    unsigned char rgba[16] = {0}, target[16 * 16 * 4] = {0};
    FVM_RasterSurface surface = {target, 16, 16, 16 * 4};
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    FVM_StageVideoInfo info;
    info.struct_size = sizeof(info);
    return fvm_stage_video_info(context, 0, &info) == FVM_OK && info.attached &&
        info.frame_status == FVM_OK && info.video_width == 2 && info.video_height == 2 &&
        info.frame_bytes == sizeof(expected) &&
        fvm_stage_video_copy(context, 0, info.revision, rgba, sizeof(rgba)) == FVM_OK &&
        std::memcmp(rgba, expected, sizeof(rgba)) == 0 &&
        fvm_stage_video_composite(context, &surface, &view) == FVM_OK &&
        std::memcmp(target + (4 * 16 + 3) * 4, expected, 4) == 0 &&
        std::memcmp(target + (4 * 16 + 6) * 4, expected + 4, 4) == 0 &&
        std::memcmp(target + (7 * 16 + 3) * 4, expected + 8, 4) == 0 &&
        std::memcmp(target + (7 * 16 + 6) * 4, expected + 12, 4) == 0 &&
        target[(4 * 16 + 2) * 4 + 3] == 0;
}


/* EN: Verify camera attach, mute, resume and revocation without immediate render callbacks.
 * RU: Проверить привязку камеры, mute, возобновление и отзыв без немедленного render callback. */
bool camera_lifecycle(FVM_Context *context, Source &source, const Trace &trace)
{
    FVM_StageVideoInfo info;
    info.struct_size = sizeof(info);
    FVM_Object *camera = context->avm1_camera;
    return camera && fvm_gc_pin(context, camera) == FVM_OK &&
        camera_snapshot(context) && trace.lines.size() == 16 &&
        fvm_stage_video_attach_camera(context, 0, source.stream) == FVM_INVALID_ARGUMENT &&
        camera_snapshot(context) &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 17 &&
        fvm_avm1_camera_frame(context, 0) == FVM_OK && trace.lines.size() == 17 &&
        fvm_stage_video_info(context, 0, &info) == FVM_OK && info.attached &&
        info.frame_status == FVM_NOT_FOUND && !info.video_width && !info.video_height && !info.frame_bytes &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 18 &&
        camera_picture(context) && camera_snapshot(context) && trace.lines.size() == 18 &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 19 &&
        fvm_avm1_set_camera_source(context, 0) == FVM_OK && trace.lines.size() == 19 &&
        fvm_stage_video_attach_camera(context, 0, camera) == FVM_INVALID_ARGUMENT &&
        fvm_gc_unpin(context, camera) == FVM_OK &&
        fvm_stage_video_info(context, 0, &info) == FVM_OK && !info.attached &&
        info.frame_status == FVM_NOT_FOUND && !info.video_width && !info.video_height && !info.frame_bytes &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 21 &&
        fvm_avm1_set_camera_source(context, "Replacement") == FVM_OK && camera_picture(context) &&
        fvm_stage_video_info(context, 0, &info) == FVM_OK && !info.attached &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 21;
}


/* EN: Version gate failures must not execute any ABC.
 * RU: Отказ допуска версии не должен исполнять ABC. */
bool deny(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film, FVM_AVM2ApiProfile profile)
{
    FVM_Context *context = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, engine, 0) == FVM_OK &&
        fvm_load_memory(context, &film[0], film.size()) == FVM_UNSUPPORTED &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        !stats.interpreter_entries && !stats.native_entries;
    fvm_context_destroy(context);
    return ok;
}


/* EN: Compare native metadata against the guest's mutations, with GC and
 * removal/recreation after every owner presentation boundary.
 * RU: Сверить нативные метаданные с изменениями гостя, включая GC,
 * удаление и повторное создание на границах вывода владельца. */
bool play(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film,
          const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    FVM_StageVideoInfo info;
    info.struct_size = sizeof(info);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    FVM_StageVideoSampling sampling;
    Trace trace;
    Source source = {0, 0};
    Clock = 1000.0;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, engine, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_stage_video_configure(context, 2) == FVM_OK &&
        fvm_avm1_set_data_request_ex(context, acquire, &source) == FVM_OK &&
        first_frame(film, trace, context) == FVM_OK && trace.lines.size() == 4 &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_video_info(context, 0, &info) == FVM_OK && info.attached &&
        info.placement.x == 3 && info.placement.y == 4 &&
        info.placement.width == 50 && info.placement.height == 40 &&
        info.placement.depth == -3 && info.video_width == 0 && info.video_height == 0 &&
        fvm_stage_video_get_sampling(context, 0, &sampling) == FVM_OK &&
        sampling.pan_x == -0.5 && sampling.pan_y == 0.25 &&
        sampling.zoom_x == 2 && sampling.zoom_y == 3 &&
        fvm_stage_video_info(context, 1, &info) == FVM_OK && !info.attached &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 6 &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 6 &&
        decoded(context, source) && trace.lines.size() == 6 &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_video_configure(context, 1) == FVM_OK && trace.lines.size() == 6 &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 8 &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_video_configure(context, 2) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 9 &&
        fvm_stage_video_info(context, 0, &info) == FVM_OK && !info.attached &&
        info.placement.width == 50 &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 11 &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 11 &&
        fvm_stage_video_attach(context, 0, source.stream) == FVM_OK && trace.lines.size() == 11 &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 12 &&
        fvm_stage_video_attach(context, 0, 0) == FVM_OK &&
        fvm_stage_video_attach(context, 0, source.stream) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 12 &&
        fvm_stage_video_attach(context, 0, 0) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 13 &&
        fvm_stage_video_configure(context, 0) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && trace.lines.size() == 14 &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_avm1_set_camera_source(context, "Fixture Video") == FVM_OK &&
        camera_picture(context) &&
        fvm_stage_video_configure(context, 1) == FVM_OK &&
        fvm_stage_video_attach_camera(context, 0, context->avm1_camera) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK &&
        fvm_stage_video_info(context, 0, &info) == FVM_OK && info.attached &&
        info.placement.x == 3 && info.placement.width == 4 &&
        fvm_stage_video_get_sampling(context, 0, &sampling) == FVM_OK &&
        sampling.pan_x == 0 && sampling.pan_y == 0 &&
        sampling.zoom_x == 1 && sampling.zoom_y == 1 &&
        camera_lifecycle(context, source, trace) && trace.lines == expected &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (engine == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks :
            !stats.native_entries && stats.interpreter_entries);
    if (!ok)
    {
        std::fprintf(stderr, "StageVideo objects engine=%d got %lu lines\n",
            engine, static_cast<unsigned long>(trace.lines.size()));
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace.lines[i].c_str());
        }
    }
    else
    {
        std::printf("PASS StageVideo objects engine=%d native=%lu fallback=%lu\n",
            engine, static_cast<unsigned long>(stats.native_entries),
            static_cast<unsigned long>(stats.fallbacks));
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Replace only the test port's monotonic clock; production clock unchanged.
 * RU: Подменить монотонные часы только в тестовом порте; штатные часы неизменны. */
extern "C" int fvm_port_monotonic_ms(double *out)
{
    if (!out)
    {
        return 0;
    }
    *out = Clock;
    return 1;
}


/* EN: Read independent source-built movie and trace; no binary fixtures committed.
 * RU: Прочитать независимо собранный фильм и трассу; бинарники не коммитятся. */
int main(int argc, char **argv)
{
    if (argc != 5 || std::strcmp(argv[4], "1"))
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    const bool old = !std::strcmp(argv[1], "--unsupported-reference");
    if (!old && std::strcmp(argv[1], "--reference"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes film(start, std::istreambuf_iterator<char>());
    std::ifstream trace(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(trace, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || (old ? film[3] != 10 : (film[3] != 11 && film[3] != 12)) ||
        expected.size() != 21 || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode engines[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool ok = true;
    for (size_t i = 0; i < sizeof(engines) / sizeof(*engines); ++i)
    {
        ok = deny(runtime, engines[i], film, FVM_AVM2_API_FP10_1) && ok;
        if (old)
        {
            ok = deny(runtime, engines[i], film, FVM_AVM2_API_AUTO) && ok;
        }
        else
        {
            ok = play(runtime, engines[i], film, expected) && ok;
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* Copyright (c) 2026 bhgv
 * EN: Real generated ScreenVideo source, no display-list Video or FFmpeg dependency.
 * RU: Реальный генерируемый ScreenVideo без Video в списке сцены и зависимости FFmpeg.
 */
#define FVM_SCENE_FIXTURE_ONLY
#include "swf_scene.cpp"
#include "../src/standard/connection/net_stream.hpp"
#include "flashvm/avm1_data.h"
#include "flashvm/avm2_net_stream.h"
#include "flashvm/avm1_camera.h"
#include "flashvm/avm1_connections.h"
#include "flashvm/stage.h"
#include "flashvm/stage_video.h"
#include "stage_video_screen_fixture.hpp"

namespace
{
double clock_ms = 1000.0; /* Independent owner clock / Независимое время владельца. */

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "stage video line %d: %s\n", __LINE__, #condition); \
    std::exit(EXIT_FAILURE); } } while (0)


/* EN: Capture the exact request serial of one local progressive source.
 * RU: Сохранить точный номер запроса локального порционного источника. */
struct Request
{
    FVM_Object *stream;     /* Borrowed from the retained plane / Заимствован из плоскости. */
    unsigned long serial;  /* Source request identity / Идентификатор запроса. */
};


/* EN: Accept only the original local fixture; delivery occurs later on owner.
 * RU: Принять только локальный тестовый источник; доставка позднее у владельца. */
FVM_Result acquire(FVM_Context *, FVM_Object *stream, const FVM_AVM1DataRequestInfo *info,
    unsigned long serial, void *userdata)
{
    if (info->method != FVM_AVM1_DATA_GET || !(info->flags & FVM_AVM1_DATA_STREAM_BODY) ||
        info->url_size != 8 || std::memcmp(info->url, "clip.flv", 8))
    {
        return FVM_INVALID_ARGUMENT;
    }
    Request &request = *static_cast<Request *>(userdata);
    request.stream = stream;
    request.serial = serial;
    return FVM_OK;
}


/* EN: Invoke a native AVM1 method; result remains borrowed on owner.
 * RU: Вызвать нативный метод AVM1; результат заимствован у владельца. */
void call(FVM_Context *context, FVM_Object *object, const char *name, const FVM_Value *argument = 0)
{
    FVM_Value result;
    CHECK(fvm_object_call(context, object, name, argument ? 1U : 0U, argument, &result) == FVM_OK);
}


/* EN: Read current plane metadata with the correct ABI size.
 * RU: Прочитать состояние плоскости с верным размером ABI. */
FVM_StageVideoInfo info(FVM_Context *context, unsigned int index)
{
    FVM_StageVideoInfo value;
    value.struct_size = sizeof(value);
    CHECK(fvm_stage_video_info(context, index, &value) == FVM_OK);
    return value;
}


/* EN: Check decoded RGBA and return the revision used to read it.
 * RU: Проверить декодированный RGBA и вернуть его revision. */
unsigned long check_color(FVM_Context *context, unsigned int index,
    unsigned char red, unsigned char green, unsigned char blue)
{
    FVM_StageVideoInfo value = info(context, index);
    CHECK(value.attached && value.frame_status == FVM_OK && value.video_width == 1 &&
        value.video_height == 1 && value.frame_bytes == 4);
    unsigned char rgba[4] = {0, 0, 0, 0};
    CHECK(fvm_stage_video_copy(context, index, value.revision, rgba, sizeof(rgba)) == FVM_OK);
    CHECK(rgba[0] == red && rgba[1] == green && rgba[2] == blue && rgba[3] == 255);
    return value.revision;
}


/* EN: Poll on the regular transport clock while no ordinary Video exists.
 * RU: Опросить транспорт на штатных часах, когда обычного Video нет. */
void stream_tick(FVM_Context *context, double elapsed)
{
    clock_ms += elapsed;
    CHECK(fvm_avm1_poll_connections(context, 0) == FVM_OK);
}


/* [GC:] EN: Test two native camera consumers and explicit host replacement.
 * RU: Проверить два нативных получателя камеры и явную замену источника хостом. */
void cameras(FVM_Context *context, FVM_Context *other)
{
    CHECK(fvm_stage_video_configure(context, 2) == FVM_OK);
    CHECK(fvm_avm1_set_camera_source(context, "Camera A") == FVM_OK);
    FVM_Object *camera = context->avm1_camera;
    CHECK(camera && fvm_gc_pin(context, camera) == FVM_OK);
    CHECK(fvm_stage_video_attach_camera(other, 0, camera) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_stage_video_attach(context, 0, camera) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_stage_video_attach_camera(context, 0, camera) == FVM_OK);
    CHECK(fvm_stage_video_attach_camera(context, 1, camera) == FVM_OK);
    const FVM_StageVideoHost &host = context->stage_video;
    CHECK(host.planes[0].source == host.planes[1].source);
    CHECK(host.sources[host.planes[0].source].refs == 2);
    CHECK(info(context, 0).attached && info(context, 0).frame_status == FVM_NOT_FOUND);
    unsigned char rgba[] = {7, 13, 23, 255};
    FVM_MediaFrame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.kind = FVM_MEDIA_VIDEO;
    frame.data = rgba;
    frame.size = frame.stride = sizeof(rgba);
    frame.width = frame.height = 1;
    CHECK(fvm_avm1_camera_frame(context, &frame) == FVM_OK);
    const unsigned long revision = check_color(context, 0, 7, 13, 23);
    check_color(context, 1, 7, 13, 23);
    CHECK(host.sources[host.planes[0].source].bytes == sizeof(rgba));
    CHECK(fvm_stage_video_attach_camera(context, 0, camera) == FVM_OK);
    CHECK(info(context, 0).revision == revision);
    CHECK(fvm_stage_video_attach_camera(context, 1, 0) == FVM_OK);
    CHECK(!info(context, 1).attached && host.sources[host.planes[0].source].refs == 1);
    CHECK(fvm_stage_video_attach_camera(context, 1, camera) == FVM_OK);
    check_color(context, 1, 7, 13, 23);
    CHECK(fvm_avm1_set_camera_source(context, "Camera B") == FVM_OK);
    CHECK(!info(context, 0).attached && !info(context, 1).attached);
    CHECK(fvm_stage_video_attach_camera(context, 0, camera) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_gc_unpin(context, camera) == FVM_OK && fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(fvm_stage_video_attach_camera(context, 0, context->avm1_camera) == FVM_OK);
    CHECK(info(context, 0).frame_status == FVM_NOT_FOUND);
    CHECK(fvm_avm1_set_camera_source(context, 0) == FVM_OK && !info(context, 0).attached);
    CHECK(fvm_stage_video_configure(context, 1) == FVM_OK);
}


/* [GC:] EN: Load minimal source-generated SWF for the legacy classes.
 * RU: Загрузить минимальный SWF из генератора для классов AVM1. */
Bytes source_movie(FVM_Context *context)
{
    Bytes tags, empty;
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes swf = movie(tags, 1);
    CHECK(fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK);
    return swf;
}
}


#include "stage_video_mp4.hpp"


/* EN: Deterministic owner time in milliseconds; no modification to core clock.
 * RU: Детерминированное время владельца в мс, без изменения часов ядра. */
extern "C" int fvm_port_monotonic_ms(double *out)
{
    if (!out)
    {
        return 0;
    }
    *out = clock_ms;
    return 1;
}


/* [GC:] EN: Check real decoded frames, no ordinary Video targets, roots and
 * shared storage, timing, clear, stale copies and movie replacement.
 * RU: Проверить реальные кадры без обычного Video, корни и общую память,
 * тайминг, очистку, просроченные копии и замену фильма. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Context *other = 0;
    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_context_create(runtime, &other) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    const Bytes swf = source_movie(context);
    unsigned int count = 99;
    CHECK(fvm_stage_video_count(context, &count) == FVM_OK && count == 0);
    CHECK(fvm_stage_video_configure(context, 2) == FVM_OK);
    CHECK(fvm_stage_video_configure(other, 1) == FVM_OK);
    CHECK(fvm_stage_video_configure(context, FVM_STAGE_VIDEO_MAX_PLANES + 1U) == FVM_INVALID_ARGUMENT);

    FVM_Object *connection = 0;
    FVM_Object *stream = 0;
    CHECK(fvm_construct(context, "NetConnection", 0, 0, &connection) == FVM_OK);
    FVM_Value argument;
    fvm_value_undefined(&argument);
    argument.type = FVM_VALUE_NULL;
    call(context, connection, "connect", &argument);
    argument.type = FVM_VALUE_OBJECT;
    argument.object = connection;
    CHECK(fvm_construct(context, "NetStream", 1, &argument, &stream) == FVM_OK);
    CHECK(fvm_stage_video_attach(other, 0, stream) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_stage_video_attach(context, 0, stream) == FVM_OK);
    CHECK(fvm_stage_video_attach(context, 1, stream) == FVM_OK);
    FVM_StageVideoPlacement box = {-2, 3, 10, 20, -1};
    CHECK(fvm_stage_video_place(context, 0, &box) == FVM_OK);
    const FVM_StageVideoInfo before = info(context, 0);
    CHECK(before.attached && before.frame_status == FVM_NOT_FOUND && before.placement.x == -2);
    box.width = -1;
    CHECK(fvm_stage_video_place(context, 0, &box) == FVM_INVALID_ARGUMENT);
    CHECK(info(context, 0).revision == before.revision && info(context, 0).placement.width == 10);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    FVM_NetStreamState *native = fvm_net::state(context, stream);
    CHECK(native && native->targets->indexed.empty());
    const FVM_StageVideoHost &host = context->stage_video;
    CHECK(host.planes[0].source == host.planes[1].source);
    CHECK(host.sources[host.planes[0].source].refs == 2);

    Request request = {0, 0};
    CHECK(fvm_avm1_set_data_request_ex(context, acquire, &request) == FVM_OK);
    CHECK(fvm_value_string(&argument, "clip.flv") == FVM_OK);
    call(context, stream, "play", &argument);
    CHECK(request.stream == stream && request.serial);
    Bytes flv;
    stage_video_fixture::header(flv);
    /* EN: Exercise the FP20 decoder policy with the local AVM1 transport fixture.
     * RU: Проверить политику FP20 декодера на локальной доставке AVM1. */
    native->version = 31;
    const unsigned char metadata[] = {2,0,10,'o','n','M','e','t','a','D','a','t','a',
        3,0,8,'r','o','t','a','t','i','o','n',0,0x40,0x56,0x80,0,0,0,0,0,0,0,9};
    flv.push_back(18);
    stage_video_fixture::big(flv, sizeof(metadata), 3);
    stage_video_fixture::big(flv, 0, 4);
    stage_video_fixture::big(flv, 0, 3);
    for (size_t i = 0; i < sizeof(metadata); ++i)
    {
        flv.push_back(metadata[i]);
    }
    stage_video_fixture::big(flv, 11 + sizeof(metadata), 4);
    CHECK(stage_video_fixture::frame(flv, 255, 0, 0, 100));
    const size_t split = flv.size();
    CHECK(stage_video_fixture::frame(flv, 0, 255, 0, 300));
    CHECK(stage_video_fixture::frame(flv, 0, 0, 255, 500));
    int redraw;
    CHECK(fvm_stage_take_update(context, &redraw) == FVM_OK && redraw);
    CHECK(fvm_avm1_data_update(context, stream, request.serial, FVM_AVM1_DATA_CHUNK, flv.begin(), split) == FVM_OK);
    stream_tick(context, 0);
    CHECK(fvm_stage_take_update(context, &redraw) == FVM_OK && redraw);
    int configured = 0, angle = 0;
    CHECK(fvm_stage_video_get_rotation(context, 0, &configured, &angle) == FVM_OK);
    CHECK(configured == FVM_STAGE_VIDEO_ROTATION_AUTO && angle == 90);
    CHECK(!native->metadata_sent && native->targets->properties.find("$metadata") != native->targets->properties.end());
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    const unsigned long red = check_color(context, 0, 255, 0, 0);
    check_color(context, 1, 255, 0, 0);
    CHECK(host.sources[host.planes[0].source].bytes == 4);
    /* EN: Real decoded red in the host viewport, not a synthetic renderer color.
     * RU: Реальный декодированный красный кадр в viewport хоста. */
    unsigned char raster[4U * 4U * 4U] = {0};
    FVM_RasterSurface target = {raster, 4, 4, 16};
    const FVM_Affine view = {1, 0, 0, 1, 0, -3};
    CHECK(fvm_stage_video_composite(context, &target, &view) == FVM_OK);
    CHECK(raster[0] == 255 && raster[1] == 0 && raster[2] == 0 && raster[3] == 255);

    CHECK(fvm_stage_video_attach(context, 0, stream) == FVM_OK && info(context, 0).revision == red);
    CHECK(fvm_avm1_data_update(context, stream, request.serial, FVM_AVM1_DATA_COMPLETE, flv.begin(), flv.size()) == FVM_OK);
    stream_tick(context, 0);
    stream_tick(context, 200);
    const unsigned long green = check_color(context, 0, 0, 255, 0);
    CHECK(green != red);
    CHECK(native->metadata_sent && native->targets->properties.find("$metadata") == native->targets->properties.end());
    CHECK(fvm_stage_video_get_rotation(context, 1, &configured, &angle) == FVM_OK && angle == 90);
    check_color(context, 1, 0, 255, 0);
    unsigned char sentinel[4] = {7, 7, 7, 7};
    CHECK(fvm_stage_video_copy(context, 0, red, sentinel, sizeof(sentinel)) == FVM_NOT_FOUND);
    CHECK(fvm_stage_video_copy(context, 0, green, sentinel, 3) == FVM_INVALID_ARGUMENT && sentinel[0] == 7);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(fvm_stage_video_configure(context, 1) == FVM_OK);
    CHECK(host.sources[host.planes[0].source].refs == 1);
    stream_tick(context, 200);
    check_color(context, 0, 0, 0, 255);

    CHECK(fvm_net::receive_track(*native, false, false, -1) == FVM_OK);
    CHECK(info(context, 0).frame_status == FVM_NOT_FOUND);
    CHECK(fvm_net::receive_track(*native, false, true, -1) == FVM_OK);
    check_color(context, 0, 0, 0, 255);
    call(context, stream, "close");
    CHECK(fvm_stage_video_get_rotation(context, 0, &configured, &angle) == FVM_OK && angle == 0);
    CHECK(info(context, 0).attached && info(context, 0).frame_status == FVM_NOT_FOUND);
    mp4_fixture::Trace trace = {false, false, 0};
    mp4_fixture::exercise(context, other, request, trace);
    CHECK(fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK);
    CHECK(fvm_stage_video_count(context, &count) == FVM_OK && count == 1);
    CHECK(!info(context, 0).attached && info(context, 0).placement.width == 0);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(context->net_streams == 0 && host.sources[0].object == 0);
    cameras(context, other);
    CHECK(!info(other, 0).attached && info(other, 0).frame_status == FVM_NOT_FOUND);
    fvm_context_destroy(other);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    std::puts("PASS StageVideo shared ScreenVideo and Camera planes, owner redraw, GC, stale revisions, clear and replacement");
    return EXIT_SUCCESS;
}

/* Copyright (c) 2026 bhgv
 * EN: Drive an authored Video through AVM1 NetStream and raw host data completion.
 * RU: Управление авторским Video через AVM1 NetStream и двоичный ответ транспорта.
 */
#define FVM_SCENE_FIXTURE_ONLY
#include "swf_scene.cpp"
#include "../src/swf/video.hpp"
#include "flashvm/avm1_connections.h"
#include "flashvm/avm1_data.h"
#include "flashvm/gc.h"
#include "flashvm/property.h"
#include "flashvm/swf.h"
#include <zlib.h>

namespace
{
double now = 1000; /* Independent monotonic clock owned by this test process. */


/* EN: Stop at the first incorrect observable result.
 * RU: Остановить тест на первом неверном наблюдаемом результате. */
void check(bool valid, const char *description)
{
    if (!valid)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Append width bytes of a big-endian fixture field.
 * RU: Записать width байтов поля со старшего к младшему. */
void be(Bytes &out, unsigned long value, unsigned width)
{
    while (width)
    {
        --width;
        out.push_back(static_cast<unsigned char>(value >> (width * 8)));
    }
}


/* EN: Encode one 1×1 ScreenVideo frame with a known BGR sample.
 * RU: Закодировать кадр ScreenVideo 1×1 с известным значением BGR. */
void picture(Bytes &body, unsigned long rgb, unsigned long time)
{
    unsigned char raw[3] = {static_cast<unsigned char>(rgb), static_cast<unsigned char>(rgb >> 8),
        static_cast<unsigned char>(rgb >> 16)};
    unsigned char zdata[64];
    unsigned long count = sizeof(zdata);
    check(compress(zdata, &count, raw, sizeof(raw)) == Z_OK, "compress one independent fixture tile");
    const unsigned long size = count + 7;
    body.push_back(9);
    be(body, size, 3);
    be(body, time, 3);
    body.push_back(static_cast<unsigned char>(time >> 24));
    be(body, 0, 3);
    body.push_back(0x13);
    be(body, 1, 2);
    be(body, 1, 2);
    be(body, count, 2);
    for (size_t i = 0; i < count; ++i)
    {
        body.push_back(zdata[i]);
    }
    be(body, 11 + size, 4);
}


/* EN: Load the authored SWF's empty named 7×9 screen as a real timeline instance.
 * RU: Загрузить именованный пустой экран 7×9 как экземпляр на шкале времени SWF. */
FVM_Object *movie_screen(FVM_Context *context, FVM_Object **root)
{
    Bytes cover, definition, blank;
    u16(definition, 1);
    u16(definition, 0);
    u16(definition, 7);
    u16(definition, 9);
    definition.push_back(0);
    definition.push_back(FVM_VIDEO_EMPTY);
    tag(cover, FVM_SWF_DEFINE_VIDEO, definition);
    tag(cover, 26, place(0x22, 1, 1, 0, 0, "display"));
    tag(cover, 1, blank);
    tag(cover, 0, blank);
    const Bytes source = movie(cover, 1);
    check(fvm_load_memory(context, source.begin(), source.size()) == FVM_OK &&
        fvm_swf_root(context, root) == FVM_OK && fvm_movieclip_advance(context, *root, 1) == FVM_OK,
        "load and place an empty authored display");
    FVM_Value screen;
    check(fvm_object_get(context, *root, "display", &screen) == FVM_OK && screen.type == FVM_VALUE_OBJECT,
        "read the named screen");
    return screen.object;
}


/* EN: Call a public method and return its result.
 * RU: Вызвать публичный метод и вернуть результат. */
FVM_Value invoke(FVM_Context *context, FVM_Object *object, const char *method, const FVM_Value *argument = 0)
{
    FVM_Value value;
    check(fvm_object_call(context, object, method, argument ? 1 : 0, argument, &value) == FVM_OK, method);
    return value;
}


/* EN: Read a public property through the owner API.
 * RU: Прочитать свойство через API потока-владельца. */
FVM_Value property(FVM_Context *context, FVM_Object *object, const char *name)
{
    FVM_Value value;
    check(fvm_object_get(context, object, name, &value) == FVM_OK, name);
    return value;
}


struct Trace
{
    FVM_Object *target;   /* Last GET target, retained elsewhere by the attached display. */
    unsigned long serial; /* Last request ID issued by the VM. */
    fvm_detail::vector<fvm_detail::string> events; /* Ordered onStatus codes. */

    Trace() : target(0), serial(0)
    {
    }
};


/* [GC:] EN: Accept only the expected binary load URL and retain its serial in the harness.
 * RU: Принять только ожидаемый URL двоичной загрузки и сохранить её serial в тесте. */
FVM_Result acquire(FVM_Context *, FVM_Object *object, const FVM_AVM1DataRequestInfo *info,
    unsigned long serial, void *userdata)
{
    check(info->method == FVM_AVM1_DATA_GET && (info->flags & FVM_AVM1_DATA_STREAM_BODY) && info->url_size == 8 && !std::memcmp(info->url, "clip.flv", 8),
        "play asks the existing source policy for the correct file");
    Trace &trace = *static_cast<Trace *>(userdata);
    trace.target = object;
    trace.serial = serial;
    return FVM_OK;
}


/* [GC:] EN: Record one native status code from an actual ActionScript method invocation.
 * RU: Сохранить код события из вызванного метода ActionScript. */
FVM_Result status(FVM_Context *context, FVM_Object *, unsigned count, const FVM_Value *args, FVM_Value *,
    void *userdata)
{
    check(count == 1 && args[0].type == FVM_VALUE_OBJECT, "status carries a native event");
    const FVM_Value code = property(context, args[0].object, "code");
    check(code.type == FVM_VALUE_STRING, "status code string");
    static_cast<Trace *>(userdata)->events.push_back(fvm_detail::string(code.string, fvm_value_string_size(&code)));
    return FVM_OK;
}


/* EN: Assert that the latest event has the selected status code.
 * RU: Проверить код последнего события. */
void event(const Trace &trace, const char *code)
{
    check(!trace.events.empty() && trace.events.back() == code, code);
}


/* EN: Confirm the selected RGB picture fills the authored rectangle.
 * RU: Проверить, что кадр заполняет авторский прямоугольник. */
void render(FVM_Context *context, FVM_Object *root, unsigned long expected)
{
    unsigned char pixels[8 * 10 * 4] = {0};
    FVM_RasterSurface target = {pixels, 8, 10, 8 * 4};
    const FVM_Result result = fvm_movieclip_render(context, root, &target);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (result == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    const unsigned char *sample = pixels + (8 * 8 + 6) * 4;
    const unsigned long actual = (static_cast<unsigned long>(sample[3]) << 24) |
        (static_cast<unsigned long>(sample[0]) << 16) | (static_cast<unsigned long>(sample[1]) << 8) | sample[2];
    check(result == FVM_OK && actual == expected, "render exact frame in scaled authored bounds");
}


/* EN: Advance the independent clock, polling owner work at a safe point.
 * RU: Продвинуть независимые часы и опросить владельца в безопасной точке. */
void stream_tick(FVM_Context *context, double elapsed)
{
    now += elapsed;
    check(fvm_avm1_poll_connections(context, 0) == FVM_OK, "poll owner playback");
}
}


/* EN: Supply deterministic milliseconds through the normal port contract.
 * RU: Предоставить детерминированное время через контракт порта. */
extern "C" int fvm_port_monotonic_ms(double *output)
{
    if (!output)
    {
        return 0;
    }
    *output = now;
    return 1;
}


/* EN: Check decoded video, raw request fencing, seeks and connection shutdown.
 * RU: Проверить декодирование, просроченные запросы, перемотку и закрытие соединения. */
int main()
{
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Config config;
    check(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK, "start VM");
    FVM_Object *root = 0, *connection = 0, *stream = 0;
    FVM_Object *screen = movie_screen(context, &root);
    check(fvm_construct(context, "NetConnection", 0, 0, &connection) == FVM_OK, "construct NetConnection");
    FVM_Value null_value, connection_value, path, stream_value;
    fvm_value_undefined(&null_value);
    null_value.type = FVM_VALUE_NULL;
    check(invoke(context, connection, "connect", &null_value).boolean, "connect locally");
    fvm_value_undefined(&connection_value);
    connection_value.type = FVM_VALUE_OBJECT;
    connection_value.object = connection;
    check(fvm_construct(context, "NetStream", 1, &connection_value, &stream) == FVM_OK, "construct NetStream");
    stream_value = connection_value;
    stream_value.object = stream;
    invoke(context, screen, "attachVideo", &stream_value);
    check(fvm_gc_collect(context, 0) == FVM_OK, "retain stream and connection through their attached Video");
    Trace trace;
    check(fvm_object_define_method_rooted(context, stream, "onStatus", status, &trace, 0) == FVM_OK &&
        fvm_avm1_set_data_request_ex(context, acquire, &trace) == FVM_OK &&
        fvm_value_string(&path, "clip.flv") == FVM_OK, "install the binary GET transport and status handler");
    invoke(context, stream, "play", &path);
    const unsigned long displaced = trace.serial;
    invoke(context, stream, "play", &path);
    check(displaced && trace.serial != displaced && trace.target == stream &&
        fvm_avm1_data_update(context, stream, displaced, FVM_AVM1_DATA_FAILED, 0, 0) == FVM_NOT_FOUND,
        "replace a request without letting late completion change playback");

    const unsigned char header[] = {'F', 'L', 'V', 1, 1, 0, 0, 0, 9, 0, 0, 0, 0};
    Bytes flv;
    flv.assign(header, header + sizeof(header));
    picture(flv, 0xff0000, 0);
    const size_t first_picture = flv.size();
    picture(flv, 0x00ff00, 200);
    picture(flv, 0x0000ff, 400);
    const size_t before_play = trace.events.size();
    check(fvm_avm1_data_update(context, stream, trace.serial, FVM_AVM1_DATA_PROGRESS, 0, 4) == FVM_OK &&
        property(context, stream, "bytesLoaded").number == 4, "keep count-only progress for existing hosts");
    check(fvm_avm1_data_update(context, stream, trace.serial, FVM_AVM1_DATA_CHUNK, flv.begin(), 4) == FVM_OK &&
        fvm_avm1_data_update(context, stream, trace.serial, FVM_AVM1_DATA_CHUNK, flv.begin() + 4,
            first_picture - 5) == FVM_OK && trace.events.size() == before_play,
        "an incomplete header or first tag cannot start playback");
    check(fvm_avm1_data_update(context, stream, trace.serial, FVM_AVM1_DATA_CHUNK,
            flv.begin() + first_picture - 1, 1) == FVM_OK &&
        property(context, stream, "bytesLoaded").number == first_picture &&
        property(context, stream, "bytesTotal").number == 0, "play a complete tag while HTTP is still pending");
    event(trace, "NetStream.Play.Start");
    stream_tick(context, 0);
    render(context, root, 0xffff0000UL);
    stream_tick(context, 600);
    check(trace.events.size() == before_play + 1 && property(context, stream, "time").number == 0,
        "wait at the buffered edge without sending Play.Stop or advancing time");
    check(fvm_avm1_data_update(context, stream, trace.serial, FVM_AVM1_DATA_COMPLETE, flv.begin(), flv.size()) == FVM_OK &&
        property(context, stream, "bytesTotal").number == flv.size() && trace.events.size() == before_play + 1,
        "append only the rest of the full terminal body without restarting playback");
    check(property(context, screen, "width").number == 1 && property(context, screen, "_width").number == 7,
        "retain separate decoded and authored widths");
    stream_tick(context, 200);
    render(context, root, 0xff00ff00UL);
    invoke(context, stream, "pause");
    stream_tick(context, 300);
    render(context, root, 0xff00ff00UL);
    check(property(context, stream, "time").number == 0.2, "paused stream keeps its timestamp");

    FVM_Value begin;
    fvm_value_number(&begin, 0);
    invoke(context, stream, "seek", &begin);
    event(trace, "NetStream.Seek.Notify");
    stream_tick(context, 0);
    render(context, root, 0xffff0000UL);
    invoke(context, stream, "pause");
    stream_tick(context, 400);
    render(context, root, 0xff0000ffUL);
    event(trace, "NetStream.Play.Stop");
    const size_t stopped = trace.events.size();
    stream_tick(context, 100);
    check(trace.events.size() == stopped, "dispatch end-of-file only once");

    invoke(context, stream, "play", &path);
    flv.back() ^= 1;
    check(fvm_avm1_data_update(context, stream, trace.serial, FVM_AVM1_DATA_COMPLETE, flv.begin(), flv.size()) == FVM_OK,
        "invalid backwards link fails playback without failing the runtime");
    event(trace, "NetStream.Play.Failed");
    invoke(context, stream, "play", &path);
    invoke(context, connection, "close");
    check(!property(context, connection, "connected").boolean &&
        fvm_avm1_data_update(context, stream, trace.serial, FVM_AVM1_DATA_COMPLETE, flv.begin(), flv.size()) ==
            FVM_NOT_FOUND, "close invalidates a queued load");
    invoke(context, screen, "attachVideo", &null_value);
    render(context, root, 0);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}

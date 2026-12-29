/* Copyright (c) 2026 bhgv
 * [GC:] EN: Generate moov boxes and test metadata on the ScreenVideo transport.
 * RU: Сгенерировать блоки moov и проверить метаданные с транспортом ScreenVideo.
 */
#ifndef FVM_TEST_STAGE_VIDEO_MP4_HPP
#define FVM_TEST_STAGE_VIDEO_MP4_HPP /* Test fixture / Тестовые данные. */

#include "stage_video_mp4_boxes.hpp"

namespace mp4_fixture
{


/* EN: Record callback expectations while the owning test is alive.
 * RU: Хранить ожидания обработчика до завершения теста. */
struct Trace
{
    bool strings;  /* FP24 XML / Строки FP24. */
    bool merged;   /* FLV plus MP4 / Совмещённые данные. */
    unsigned seen; /* Delivery count / Число вызовов. */
};


/* [GC:] EN: Check the native GC guard on context, then verify args against
 * the expected arrays and count stored in userdata. Ignore receiver and return slot.
 * RU: Проверить запрет GC внутри обработчика context, сверить args с массивами и
 * счётчиком из userdata. Получатель и место результата не используются. */
FVM_Result metadata(FVM_Context *context, FVM_Object *, unsigned count, const FVM_Value *args, FVM_Value *,
    void *userdata)
{
    Trace &trace = *static_cast<Trace *>(userdata);
    CHECK(count == 1 && args[0].type == FVM_VALUE_OBJECT);
    CHECK(fvm_gc_collect(context, 0) == FVM_INVALID_ARGUMENT);
    FVM_Object *info = args[0].object;
    FVM_Value value;
    CHECK(fvm_object_get(context, info, "trackHeaderBoxMatrix", &value) == FVM_OK);
    CHECK(value.type == FVM_VALUE_OBJECT && value.object->indexed.size() == 9);
    CHECK(value.object->indexed[1].number == -1 && value.object->indexed[3].number == 1);
    CHECK(value.object->indexed[6].number == -1.5 && value.object->indexed[8].number == 1);
    CHECK(fvm_object_get(context, info, "movieHeaderBoxMatrix", &value) == FVM_OK);
    CHECK(value.type == FVM_VALUE_OBJECT && value.object->indexed[0].number == -1);
    if (trace.merged)
    {
        CHECK(fvm_object_get(context, info, "rotation", &value) == FVM_OK && value.number == 180);
    }
    if (trace.strings)
    {
        CHECK(fvm_object_get(context, info, "sphericalVideoInfo", &value) == FVM_OK);
        CHECK(value.type == FVM_VALUE_OBJECT && value.object->indexed.size() == 2);
        const FVM_Value &text = value.object->indexed[0];
        CHECK(text.type == FVM_VALUE_STRING && fvm_value_string_size(&text) == sizeof(xml) - 1);
        CHECK(!std::memcmp(text.string, xml, sizeof(xml) - 1));
        CHECK(value.object->indexed[1].string[3] == '4');
    }
    else
    {
        CHECK(info->properties.find("sphericalVideoInfo") == info->properties.end());
    }
    ++trace.seen;
    return FVM_OK;
}


/* EN: Submit the test box bytes for the captured progressive request.
 * RU: Передать блок bytes владельцу context для сохранённого запроса request. */
FVM_Result supply(FVM_Context *context, const Request &request, const Bytes &bytes)
{
    return fvm_avm2_net_stream_set_mp4_metadata(context, request.stream, request.serial,
        bytes.begin(), bytes.size());
}


/* [GC:] EN: Reuse the closed stream and its request on context. Check
 * other-owner rejection, rollback, profile caps, cached metadata and cleanup.
 * RU: Повторно использовать закрытый поток и request в context. Проверить отказ
 * в other, откат, профили, кэш метаданных и очистку. */
void exercise(FVM_Context *context, FVM_Context *other, Request &request, Trace &trace)
{
    FVM_Object *stream = request.stream;
    FVM_NetStreamState *native = fvm_net::state(context, stream);
    CHECK(fvm_object_define_method_rooted(context, stream, "onMetaData", metadata, &trace, 0) == FVM_OK);
    for (unsigned i = 0; i < 3; ++i)
    {
        const unsigned long stale = request.serial;
        FVM_Value url;
        CHECK(fvm_value_string(&url, "clip.flv") == FVM_OK);
        call(context, stream, "play", &url);
        Bytes input = source(2);
        native->version = 30;
        CHECK(supply(other, request, input) == FVM_INVALID_ARGUMENT);
        CHECK(supply(context, request, input) == FVM_UNSUPPORTED);
        native->version = i == 0 ? 34 : 35;
        CHECK(fvm_avm2_net_stream_set_mp4_metadata(context, stream, stale,
            input.begin(), input.size()) == FVM_NOT_FOUND);
        CHECK(supply(context, request, input) == FVM_OK);
        CHECK(supply(context, request, source(2, true)) == FVM_UNSUPPORTED);
        CHECK(supply(context, request, source(0, false, false, true)) == FVM_UNSUPPORTED);
        if (i)
        {
            CHECK(supply(context, request, source(2, false, true)) == FVM_INVALID_ARGUMENT);
            CHECK(supply(context, request, source(17)) == FVM_UNSUPPORTED);
        }
        input[8] = 1;
        CHECK(supply(context, request, input) == FVM_INVALID_ARGUMENT);
        input[8] = 0;
        input[16] = 0x7f;
        CHECK(supply(context, request, input) == FVM_INVALID_ARGUMENT);
        std::memset(input.begin(), 0, input.size());
        Bytes flv;
        stage_video_fixture::header(flv);
        trace.strings = i != 0;
        trace.merged = i == 2;
        if (trace.merged)
        {
            const unsigned char data[] = {2,0,10,'o','n','M','e','t','a','D','a','t','a',
                3,0,8,'r','o','t','a','t','i','o','n',0,0x40,0x66,0x80,0,0,0,0,0,0,0,9};
            flv.push_back(18);
            big(flv, sizeof(data), 3);
            big(flv, 0, 4);
            big(flv, 0, 3);
            for (size_t k = 0; k < sizeof(data); ++k)
            {
                flv.push_back(data[k]);
            }
            big(flv, 11 + sizeof(data), 4);
        }
        CHECK(stage_video_fixture::frame(flv, 1, 2, 3, 100));
        const size_t split = flv.size();
        CHECK(stage_video_fixture::frame(flv, 4, 5, 6, 300));
        CHECK(fvm_avm1_data_update(context, stream, request.serial, FVM_AVM1_DATA_CHUNK,
            flv.begin(), split) == FVM_OK);
        stream_tick(context, 0);
        CHECK(supply(context, request, source(0)) == FVM_NOT_FOUND);
        CHECK(trace.seen == 2 * i && fvm_gc_collect(context, 0) == FVM_OK);
        int configured = 0, angle = -1;
        CHECK(fvm_stage_video_get_rotation(context, 0, &configured, &angle) == FVM_OK && angle == 90);
        CHECK(fvm_avm1_data_update(context, stream, request.serial, FVM_AVM1_DATA_COMPLETE,
            flv.begin(), flv.size()) == FVM_OK);
        stream_tick(context, 0);
        CHECK(trace.seen == 2 * i + 1);
        FVM_Value start;
        fvm_value_undefined(&start);
        start.type = FVM_VALUE_NUMBER;
        start.number = 0;
        call(context, stream, "seek", &start);
        stream_tick(context, 0);
        stream_tick(context, 0);
        CHECK(trace.seen == 2 * i + 2);
        call(context, stream, "close");
        CHECK(native->media.mp4.empty());
    }
}
}
#endif

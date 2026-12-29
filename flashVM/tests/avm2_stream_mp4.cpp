/* Copyright (c) 2026 bhgv
 * [GC:] EN: Run original NetStream.client.onMetaData ABC under both engines.
 * RU: Запустить исходный ABC NetStream.client.onMetaData в обоих движках.
 */
#include "avm2_fixture.hpp"
#include "stage_video_screen_fixture.hpp"
#include "flashvm/avm1_data.h"
#include "flashvm/avm1_connections.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/avm2_net_stream.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>

using avm2_test::Bytes;
#include "stage_video_mp4_boxes.hpp"

namespace
{
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "MP4 line %d: %s\n", __LINE__, #x); return false; } } while (0)


/* EN: Assemble an initializer and a callback reading array element zero from
 * either sphericalVideoInfo or trackHeaderBoxMatrix, depending on XML visibility.
 * RU: Собрать инициализатор и обработчик нулевого элемента sphericalVideoInfo
 * либо trackHeaderBoxMatrix в зависимости от доступности XML в версии version. */
Bytes movie(unsigned char version, bool xml)
{
    const unsigned char prefix[] = {16,0,46,0,0,0,0,14};
    Bytes abc(prefix, prefix + sizeof(prefix));
    const char *names[] = {"NetConnection","NetStream","connect","client","play","onMetaData",
        "trace","sphericalVideoInfo","trackHeaderBoxMatrix","0","retained","flash.net","clip.flv"};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        avm2_test::string(abc, names[i]);
    }
    const unsigned char namespaces[] = {3,0x16,0,0x16,12,0,12};
    abc.insert(abc.end(), namespaces, namespaces + sizeof(namespaces));
    for (unsigned char i = 1; i < 12; ++i)
    {
        abc.push_back(7);
        abc.push_back(i < 3 ? 2 : 1);
        abc.push_back(i);
    }
    const unsigned char methods[] = {2,0,0,0,0,1,0,0,0,0,0,0,1,0,1,11,0,1,0,0,2};
    abc.insert(abc.end(), methods, methods + sizeof(methods));
    const unsigned char init[] = {
        0xd0,0x30,0x60,1,0x42,0,0xd5,0xd1,0x20,0x4f,3,1,
        0x60,2,0xd1,0x42,1,0xd6,0xd0,0xd2,0x6d,1,
        0xd2,0x2c,6,0x40,1,0x55,1,0x61,4,0xd2,0x2c,13,0x4f,5,1,0x47
    };
    unsigned char callback[] = {0x5d,7,0xd1,0x66,8,0x66,10,0x4f,7,1,0x47};
    callback[4] = xml ? 8 : 9;
    avm2_test::body(abc, 0, 3, 3, 0, 1, init, sizeof(init));
    avm2_test::body(abc, 1, 2, 2, 1, 1, callback, sizeof(callback));
    return avm2_test::movie(abc, 0, false, version);
}


/* EN: Keep the request ticket and the stream retained by the guest script.
 * RU: Запомнить номер запроса и ссылку на поток, удерживаемый гостем. */
struct Request
{
    FVM_Object *stream;    /* Script slot / Поле скрипта. */
    unsigned long serial;  /* Progressive request / Порционный запрос. */
};


/* EN: Save stream and serial in userdata for one local clip without I/O.
 * RU: Сохранить stream и serial одного локального клипа в userdata без ввода-вывода. */
FVM_Result acquire(FVM_Context *, FVM_Object *stream, const FVM_AVM1DataRequestInfo *info,
    unsigned long serial, void *userdata)
{
    Request &request = *static_cast<Request *>(userdata);
    if (request.stream || info->url_size != 8 || std::memcmp(info->url, "clip.flv", 8))
    {
        return FVM_INVALID_ARGUMENT;
    }
    request.stream = stream;
    request.serial = serial;
    return FVM_OK;
}


/* EN: Copy counted guest trace from args into the list in userdata.
 * RU: Скопировать строку trace с длиной из args в список userdata. */
FVM_Result capture(FVM_Context *, FVM_Object *, unsigned count, const FVM_Value *args, FVM_Value *, void *userdata)
{
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    static_cast<std::vector<std::string> *>(userdata)->push_back(std::string(args->string, fvm_value_string_size(args)));
    return FVM_OK;
}


/* [GC:] EN: Load the movie for version on context with profile and mode, then
 * deliver a header and two frames. Verify the callback and actual engine entries.
 * RU: В context загрузить фильм version с profile и mode, передать заголовок и
 * два кадра. Проверить обработчик и фактические входы в движок. */
bool run(FVM_Context *context, unsigned char version, FVM_AVM2ApiProfile profile, FVM_ExecutionMode mode)
{
    const bool xml = version >= 35 && profile != FVM_AVM2_API_FP23;
    const Bytes film = movie(version, xml);
    Request request = {0, 0};
    std::vector<std::string> lines;
    CHECK(fvm_context_set_avm2_local_sandbox(context, FVM_AVM2_LOCAL_FILE) == FVM_OK);
    CHECK(fvm_context_set_avm2_api_profile(context, profile) == FVM_OK);
    CHECK(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    CHECK(fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK);
    CHECK(fvm_avm1_set_data_request_ex(context, acquire, &request) == FVM_OK);
    CHECK(fvm_load_memory(context, &film[0], film.size()) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    FVM_Object *root = 0;
    CHECK(fvm_swf_root(context, &root) == FVM_OK);
    CHECK(fvm_avm1_set_trace_rooted(context, capture, &lines, 0) == FVM_OK);
    CHECK(fvm_movieclip_advance(context, root, 1) == FVM_OK);
    CHECK(request.stream && request.serial && lines.empty());
    const Bytes header = mp4_fixture::source(2);
    CHECK(fvm_avm2_net_stream_set_mp4_metadata(context, request.stream, request.serial,
        &header[0], header.size()) == FVM_OK);
    Bytes flv;
    stage_video_fixture::header(flv);
    CHECK(stage_video_fixture::frame(flv, 1, 2, 3, 100));
    const size_t split = flv.size();
    CHECK(stage_video_fixture::frame(flv, 4, 5, 6, 300));
    CHECK(fvm_avm1_data_update(context, request.stream, request.serial,
        FVM_AVM1_DATA_CHUNK, &flv[0], split) == FVM_OK);
    CHECK(fvm_avm1_poll_connections(context, 0) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK && lines.empty());
    CHECK(fvm_avm1_data_update(context, request.stream, request.serial,
        FVM_AVM1_DATA_COMPLETE, &flv[0], flv.size()) == FVM_OK);
    CHECK(fvm_avm1_poll_connections(context, 0) == FVM_OK);
    CHECK(lines.size() == 1 && lines[0] == (xml ? mp4_fixture::xml : "0"));
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(context, &stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
        stats.native_entries >= 2 && !stats.fallbacks : stats.interpreter_entries >= 2 && !stats.native_entries);
    CHECK(fvm_avm2_net_stream_dispose(context, request.stream) == FVM_OK);
    return true;
}
}


/* EN: Compare SWF34 and SWF35 at AUTO, FP23 and FP24 in both engines.
 * RU: Сравнить SWF34 и SWF35 с AUTO, FP23 и FP24 в обоих движках. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP23, FVM_AVM2_API_FP24};
    bool ok = true;
    for (unsigned i = 0; ok && i < 12; ++i)
    {
        FVM_Context *context = 0;
        ok = fvm_context_create(runtime, &context) == FVM_OK &&
            run(context, static_cast<unsigned char>(34 + i % 2), profiles[(i / 2) % 3],
                i < 6 ? FVM_EXECUTION_INTERPRETER : FVM_EXECUTION_JIT);
        fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);
    std::printf("NetStream MP4 metadata 12 guest cases %s (JIT %d)\n", ok ? "PASS" : "FAIL", fvm_jit_available());
    return ok ? 0 : 1;
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Supply analytical MP3 fixtures via the real data host and verify SWF/JIT traces.
 * RU: Поставлять аналитические MP3 через штатный хост данных и сверять трассы SWF/JIT.
 */
#include "avm2_fixture.hpp"
#include "swf_mp3_fixture.hpp"
#include "flashvm/avm1_data.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
const size_t RequestsMax = 8; /* EN/RU: Bounded host queue / Ограниченная очередь хоста. */


enum Kind
{
    Mono,    /* EN/RU: 11025 Hz local / Локальный 11025 Гц. */
    Stereo,  /* EN/RU: 48000 Hz local / Локальный 48000 Гц. */
    Foreign, /* EN/RU: Foreign final URL / Чужой конечный URL. */
    Unknown  /* EN/RU: Missing host provenance / Нет подтверждения источника. */
};


/* EN: One pinned native Sound request and its exact serial.
 * RU: Один закреплённый запрос Sound и его точный serial. */
struct Request
{
    FVM_Object *object; /* Borrowed with explicit GC pin / Заимствован с GC pin. */
    unsigned long serial; /* Ticket issued by owner / Метка владельца. */
    Kind kind; /* Host-selected analytical fixture / Аналитическая фикстура хоста. */
};


/* EN: Store accepted requests; callbacks may append but never overwrite pending entries.
 * RU: Хранить принятые запросы; callback может добавить, не переписать ожидающий. */
struct Host
{
    Request requests[RequestsMax]; /* Until delivery, retains pins / Удерживает pin до доставки. */
    size_t count; /* Accepted requests / Принятые запросы. */
};


/* [GC:] EN: Validate a counted GET path and pin its receiver for asynchronous delivery.
 * RU: Проверить GET-путь с длиной и закрепить получателя для асинхронной доставки. */
FVM_Result acquire(FVM_Context *context, FVM_Object *object, const FVM_AVM1DataRequestInfo *info,
                   unsigned long serial, void *userdata)
{
    Host &host = *static_cast<Host *>(userdata);
    if (!serial || info->method != FVM_AVM1_DATA_GET || host.count == RequestsMax)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const std::string url(info->url, info->url_size);
    Kind kind = Mono;
    if (url == "reload.mp3")
    {
        kind = Stereo;
    }
    else if (url == "foreign.mp3")
    {
        kind = Foreign;
    }
    else if (url == "unknown.mp3")
    {
        kind = Unknown;
    }
    else if (url != "tone.mp3")
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result result = fvm_gc_pin(context, object);
    if (result == FVM_OK)
    {
        Request &entry = host.requests[host.count++];
        entry.object = object;
        entry.serial = serial;
        entry.kind = kind;
    }
    return result;
}


/* [GC:] EN: Deliver an independently generated MP3 using the ordinary URL response path.
 * RU: Доставить независимо сгенерированный MP3 штатным путём ответа URL. */
FVM_Result deliver(FVM_Context *context, const Request &request)
{
    const mp3_fixture::Fixture &file = mp3_fixture::fixtures[request.kind == Stereo ? 3 : 0];
    const char *location = request.kind == Foreign ? "https://audio.example/tone.mp3" : "/fixtures/tone.mp3";
    FVM_Result result = FVM_OK;
    if (request.kind != Unknown)
    {
        result = fvm_avm1_data_update(context, request.object, request.serial, FVM_AVM1_DATA_FINAL_URL,
            location, std::strlen(location));
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_data_update(context, request.object, request.serial, FVM_AVM1_DATA_COMPLETE,
            file.data, file.size);
    }
    return result;
}


/* [GC:] EN: Run one engine without an audio device; GC between each host completion.
 * RU: Запустить один движок без аудиоустройства; GC между завершениями хоста. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
            const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Host host = {};
    Trace output;
    output.image = &image;
    FVM_Result result = fvm_load_memory(context, &image[0], image.size());
    if (result == FVM_OK)
    {
        result = fvm_standard_install(context);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_data_request_ex(context, acquire, &host);
    }
    if (result == FVM_OK)
    {
        result = fvm_execution_set_mode(context, mode, 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_swf_root(context, &output.root);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_trace_rooted(context, trace, &output, 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_advance(context, output.root, 1);
    }
    for (size_t i = 0; i < host.count && result == FVM_OK; ++i)
    {
        unsigned long reclaimed = 0;
        result = fvm_gc_collect(context, &reclaimed);
        if (result == FVM_OK)
        {
            result = deliver(context, host.requests[i]);
        }
    }

    FVM_ExecutionStats stats = {};
    stats.struct_size = sizeof(stats);
    const bool passed = result == FVM_OK && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
         stats.interpreter_entries && !stats.native_entries && !stats.fallbacks);
    std::printf("Sound.extract mode=%s status=%d requests=%lu native=%lu interpreter=%lu fallback=%lu\n",
        mode == FVM_EXECUTION_JIT ? "jit" : "interpreter", result, static_cast<unsigned long>(host.count),
        stats.native_entries, stats.interpreter_entries, stats.fallbacks);
    if (!passed)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    for (size_t i = 0; i < host.count; ++i)
    {
        fvm_gc_unpin(context, host.requests[i].object);
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Load the ASC-built SWF and expected trace; run actual interpreter and JIT.
 * RU: Загрузить собранный ASC SWF и ожидаемую трассу; запустить интерпретатор и JIT. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77; /* Explicit source-fixture requirement / Нужен собранный SWF. */
    }
    if (argc != 5 || std::strcmp(argv[1], "--reference") || std::strcmp(argv[4], "1"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes image(start, (std::istreambuf_iterator<char>()));
    std::ifstream trace_file(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(trace_file, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!input || image.empty() || expected.empty() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image, expected);
    const bool compiled = fvm_jit_available() && verify(runtime, FVM_EXECUTION_JIT, image, expected);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}

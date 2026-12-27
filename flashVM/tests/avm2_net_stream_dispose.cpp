/* Copyright (c) 2026 bhgv
 * EN: Exercise FP11.0 stream disposal in real ASC and the shared native C API.
 * RU: Проверить освобождение потока FP11.0 в реальном ASC и общем C API.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm1_data.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/avm2_net_stream.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage_video.h"
#include "../src/standard/bitmap_state.hpp"
#include "../src/standard/connection/net_stream.hpp"
#include "../src/standard/data/data_internal.hpp"
#include "../src/standard/movieclip_video.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
using namespace fvm_movieclip_storage;


/* EN: Borrow the requested stream while the document retains it.
 * RU: Заимствовать поток запроса, пока документ удерживает его. */
struct Source
{
    FVM_Object *stream; /* Current native stream / Текущий нативный поток. */
    unsigned long serial; /* Latest accepted request ID / ID последнего запроса. */
    unsigned int requests; /* Count real owner requests / Число запросов владельца. */
    std::vector<std::string> lines; /* Owned trace / Собственный trace. */

    Source() : stream(0), serial(0), requests(0)
    {
    }
};


/* EN: Accept only clip.flv, retain its serial and check stream reuse.
 * RU: Принять только clip.flv, сохранить serial и проверить повторный поток. */
FVM_Result acquire(FVM_Context *, FVM_Object *object, const FVM_AVM1DataRequestInfo *info,
    unsigned long serial, void *userdata)
{
    Source &source = *static_cast<Source *>(userdata);
    if (!serial || serial == source.serial || (source.stream && source.stream != object) ||
        info->method != FVM_AVM1_DATA_GET || !(info->flags & FVM_AVM1_DATA_STREAM_BODY) ||
        info->url_size != 8 || std::memcmp(info->url, "clip.flv", 8))
    {
        return FVM_INVALID_ARGUMENT;
    }
    source.stream = object;
    source.serial = serial;
    ++source.requests;
    return FVM_OK;
}


/* EN: Check both real retained bitmap surfaces; no rasterizer or codec is required.
 * RU: Проверить оба реальных сохранённых растра, без растризатора и кодека. */
bool surfaces(FVM_NetStreamState &stream, bool visible)
{
    if (stream.targets->indexed.size() != 2)
    {
        return false;
    }
    for (Slots::const_iterator i = stream.targets->indexed.begin(); i != stream.targets->indexed.end(); ++i)
    {
        FVM_Object *data = 0, *symbol = 0, *surface = 0, *producer = 0;
        if (!fvm_movieclip_video_state(i->second.object, data, symbol) ||
            private_object(data, fvm_net::video_source_key, producer) != FVM_OK || producer != stream.object)
        {
            return false;
        }
        const bool present = private_object(data, "swf_video_surface", surface) == FVM_OK;
        if (present != visible)
        {
            return false;
        }
        if (present)
        {
            FVM_BitmapState *bitmap = fvm_bitmap_pixels(surface);
            if (!bitmap || bitmap->disposed || bitmap->width != 1 || bitmap->height != 1 ||
                bitmap->pixels.size() != 4 || bitmap->pixels[0] != 231 ||
                bitmap->pixels[1] != 42 || bitmap->pixels[2] != 17 || bitmap->pixels[3] != 255)
            {
                return false;
            }
        }
        else
        {
            FVM_Object *paths = 0, *blank = 0;
            if (private_object(data, "paths", paths) != FVM_OK ||
                private_object(symbol, "paths", blank) != FVM_OK || paths != blank)
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Submit one original synthetic decoded pixel via the real native presentation path.
 * RU: Передать один синтетический декодированный пиксель штатным путём вывода. */
bool paint(FVM_Context *context, FVM_NetStreamState &stream)
{
    const unsigned char rgba[] = {231, 42, 17, 255};
    stream.media.pixels.assign(rgba, rgba + sizeof(rgba));
    stream.media.width = stream.media.height = 1;
    return fvm_net::present(context, stream) == FVM_OK && surfaces(stream, true);
}


/* EN: Inspect cancellation of the pending owner transfer and decoder state.
 * RU: Проверить отмену ожидающей передачи и состояния декодера. */
bool stopped(FVM_Context *context, FVM_NetStreamState &stream)
{
    FVM_Object *data = fvm_data::state(context, stream.object);
    return data && data->properties.find("serial") != data->properties.end() &&
        data->properties.find("serial")->second.number == 0 &&
        stream.media.pixels.empty() && stream.time == 0 && !stream.ticking;
}


/* EN: Trace supplies deterministic boundaries around actual guest operations.
 * RU: Trace задаёт детерминированные границы реальных гостевых операций. */
FVM_Result trace(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args,
    FVM_Value *, void *userdata)
{
    Source &source = *static_cast<Source *>(userdata);
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const std::string line(args[0].string, fvm_value_string_size(args));
    source.lines.push_back(line);
    if (line == "hidden")
    {
        return source.requests == 0 ? FVM_OK : FVM_ERROR;
    }
    FVM_NetStreamState *native = fvm_net::state(context, source.stream);
    if (!native)
    {
        return FVM_ERROR;
    }
    const bool ok = line == "paint" ? paint(context, *native) :
        line == "closed" || line == "arity" ? stopped(context, *native) && surfaces(*native, true) :
        line == "disposed" && stopped(context, *native) && surfaces(*native, false);
    if (!ok)
    {
        std::fprintf(stderr, "trace boundary failed: %s, requests=%u, targets=%lu, pixels=%lu\n",
            line.c_str(), source.requests, static_cast<unsigned long>(native->targets->indexed.size()),
            static_cast<unsigned long>(native->media.pixels.size()));
    }
    return ok ? FVM_OK : FVM_ERROR;
}


/* EN: Verify host planes and public ABI after guest play, including reuse after GC.
 * RU: Проверить плоскости хоста и C ABI после гостевого play, в том числе после GC. */
bool host_dispose(FVM_Context *context, FVM_Object *root, Source &source)
{
    FVM_NetStreamState *stream = fvm_net::state(context, source.stream);
    FVM_StageVideoInfo plane;
    plane.struct_size = sizeof(plane);
    return stream && source.requests == 3 &&
        fvm_avm2_net_stream_dispose(context, root) == FVM_INVALID_ARGUMENT &&
        fvm_avm2_net_stream_dispose(0, source.stream) == FVM_INVALID_ARGUMENT &&
        fvm_stage_video_configure(context, 1) == FVM_OK &&
        fvm_stage_video_attach(context, 0, source.stream) == FVM_OK &&
        paint(context, *stream) && fvm_stage_video_info(context, 0, &plane) == FVM_OK &&
        plane.attached && plane.frame_status == FVM_OK && plane.frame_bytes == 4 &&
        fvm_avm2_net_stream_dispose(context, source.stream) == FVM_OK &&
        stopped(context, *stream) && surfaces(*stream, false) &&
        fvm_stage_video_info(context, 0, &plane) == FVM_OK && plane.attached &&
        plane.frame_status == FVM_NOT_FOUND &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_avm2_net_stream_dispose(context, source.stream) == FVM_OK &&
        surfaces(*stream, false);
}


/* EN: Run one engine and historical profile with explicit native entry checks.
 * RU: Запустить один движок и исторический профиль с проверкой нативных входов. */
bool run(FVM_Runtime *runtime, const Bytes &film, FVM_AVM2ApiProfile profile,
    FVM_ExecutionMode mode, const std::vector<std::string> &expected, bool visible)
{
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    Source source;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ready = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_avm1_set_data_request_ex(context, acquire, &source) == FVM_OK &&
        fvm_load_memory(context, &film[0], film.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, trace, &source, 0) == FVM_OK;
    const FVM_Result played = ready ? fvm_movieclip_advance(context, root, 1) : FVM_ERROR;
    const bool ok = ready && played == FVM_OK && source.lines == expected &&
        (visible ? host_dispose(context, root, source) :
            source.requests == 0 && fvm_gc_collect(context, 0) == FVM_OK) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    std::printf("NetStreamDispose SWF %u profile %d engine %d: %s native=%lu\n",
        static_cast<unsigned int>(film[3]), profile, mode, ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0));
    if (!ok)
    {
        std::fprintf(stderr, "ready=%d result=%d requests=%u\n", ready, played, source.requests);
        for (size_t i = 0; i < source.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", source.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Read the independently compiled FWS13, then vary only its version/profile.
 * RU: Прочитать независимо скомпилированный FWS13, затем менять версию/профиль. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    if (argc != 5 || std::strcmp(argv[1], "--reference") || std::strcmp(argv[4], "1"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    Bytes film(start, std::istreambuf_iterator<char>());
    std::ifstream reference(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(reference, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || film[0] != 'F' || film[3] != 13 || expected.empty() ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1, FVM_AVM2_API_FP10_2,
        FVM_AVM2_API_FP10_3, FVM_AVM2_API_FP11_0};
    const std::vector<std::string> hidden(1, "hidden");
    bool ok = true;
    for (unsigned char version = 12; version <= 13; ++version)
    {
        film[3] = version;
        for (size_t i = 0; i < sizeof(profiles) / sizeof(*profiles); ++i)
        {
            const bool visible = version == 13 &&
                (profiles[i] == FVM_AVM2_API_AUTO || profiles[i] == FVM_AVM2_API_FP11_0);
            const std::vector<std::string> &lines = visible ? expected : hidden;
            ok = run(runtime, film, profiles[i], FVM_EXECUTION_INTERPRETER, lines, visible) && ok;
            ok = run(runtime, film, profiles[i], FVM_EXECUTION_JIT, lines, visible) && ok;
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

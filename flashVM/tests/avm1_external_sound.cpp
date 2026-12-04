/* Copyright (c) 2026 bhgv
 * EN: Exercise AVM1 file Sound loads and compare decoded PCM with independent fixtures.
 * RU: Проверить файловую загрузку Sound AVM1 и сравнить PCM с независимым эталоном.
 */
#include "flashvm/avm1_data.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "../src/swf/script_sound.h"
#include "swf_sound_fixture.hpp"
#include "swf_mp3_fixture.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
using namespace sound_fixture;


/* EN: Report the failing invariant. / RU: Сообщить о нарушенной проверке. */
void expect(bool success, const char *description)
{
    if (!success)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Accumulate request IDs and delivered load/playback events for one fixture.
 * RU: Записать ID запросов и доставленные события загрузки и воспроизведения. */
struct Trace
{
    const mp3_fixture::Fixture *fixture; /* Borrowed encoded bytes and expected source samples. */
    unsigned long serial;               /* Latest accepted GET. */
    size_t first;                       /* Expected starting sample frame. */
    unsigned int plays;                 /* Expected repetitions of the selected interval. */
    unsigned int loads;                 /* Number of terminal load events. */
    unsigned int starts;                /* Number of accepted PCM voices. */
    unsigned int stops;                 /* Number of stops for this sound's private instance. */
    unsigned int completions;           /* Number of natural playback events. */
    bool loaded;                         /* Most recent success flag passed to onLoad. */
    bool requested_stream;               /* GET opted in to incremental responses. */
    bool stream_open;                    /* Fake mixer awaits more frames until a final APPEND. */
    bool stopped;                        /* An explicit STOP suppresses completion. */
    size_t streamed;                     /* Frames delivered to the fake mixer without duplication. */
    unsigned int appends;                /* Number of APPEND requests, including the final seal. */
    FVM_Object *receiver;                /* [GC:] Borrowed separately pinned Sound test subject. */
};


/* [GC:] EN: Accept only the expected GET on the owner and record its serial.
 * RU: Принять только ожидаемый GET у владельца и сохранить serial. */
FVM_Result acquire(FVM_Context *, FVM_Object *, const FVM_AVM1DataRequestInfo *info, unsigned long serial, void *raw)
{
    expect(info->method == FVM_AVM1_DATA_GET && info->url_size == 8 &&
        !std::memcmp(info->url, "tone.mp3", 8), "loadSound issued file GET");
    Trace &trace = *static_cast<Trace *>(raw);
    trace.serial = serial;
    trace.requested_stream = (info->flags & FVM_AVM1_DATA_STREAM_BODY) != 0;
    return FVM_OK;
}


/* EN: Match the new slice against its absolute file frame, then advance the fake mixer cursor.
 * RU: Сверить новые сэмплы с их абсолютной позицией в файле и продвинуть курсор микшера. */
void streamed_pcm(const FVM_ScriptSoundRequest &request, Trace &trace)
{
    const mp3_fixture::Fixture &fixture = *trace.fixture;
    expect(request.pcm_frames <= fixture.frames - trace.streamed, "progressive frame bound");
    if (request.pcm_frames)
    {
        expect(request.pcm && request.pcm_rate == fixture.rate && request.pcm_channels == fixture.channels,
            "progressive PCM geometry");
        for (size_t i = 0; i < sizeof(mp3_fixture::positions) / sizeof(*mp3_fixture::positions); ++i)
        {
            const size_t index = mp3_fixture::positions[i];
            if (index >= trace.streamed && index - trace.streamed < request.pcm_frames)
            {
                for (unsigned int channel = 0; channel < fixture.channels; ++channel)
                {
                    const size_t sample = (index - trace.streamed) * fixture.channels + channel;
                    expect(std::labs(static_cast<long>(request.pcm[sample]) -
                        fixture.golden[i * fixture.channels + channel]) <= 2, "progressive sample matches file frame");
                }
            }
        }
    }
    trace.streamed += request.pcm_frames;
    trace.stream_open = request.stream_open != 0;
}


/* [GC:] EN: Check owned voice data before and after the provider's raw buffer goes away.
 * RU: Проверить собственные данные голоса и ограничение памяти при заимствованном PCM. */
FVM_Result mixer(FVM_Context *context, FVM_Object *, FVM_ScriptSoundRequest *request, void *raw)
{
    Trace &trace = *static_cast<Trace *>(raw);
    if (request->operation == FVM_SCRIPT_SOUND_POLL)
    {
        request->outcome = trace.stopped ? FVM_SCRIPT_SOUND_INACTIVE :
            trace.stream_open ? FVM_SCRIPT_SOUND_PENDING : FVM_SCRIPT_SOUND_COMPLETE;
        return FVM_OK;
    }
    if (request->operation == FVM_SCRIPT_SOUND_STOP)
    {
        expect(request->instance && !request->sound_id, "stop() targets the external source instance");
        ++trace.stops;
        trace.stream_open = false;
        trace.stopped = true;
        return FVM_OK;
    }
    if (request->operation == FVM_SCRIPT_SOUND_APPEND)
    {
        expect(trace.stream_open && request->instance, "APPEND targets an open voice");
        ++trace.appends;
        streamed_pcm(*request, trace);
        return FVM_OK;
    }
    if (request->operation == FVM_SCRIPT_SOUND_POSITION && trace.stream_open)
    {
        request->seconds = static_cast<double>(trace.streamed) / trace.fixture->rate;
        return FVM_OK;
    }
    expect(request->operation == FVM_SCRIPT_SOUND_START && request->pcm && request->instance && request->ticket,
        "decoded external sound uses the native provider");
    trace.stopped = false;
    if (request->stream_open)
    {
        trace.streamed = 0;
        ++trace.starts;
        FVM_Value url, arg, result;
        fvm_value_string(&url, "tone.mp3");
        fvm_value_boolean(&arg, 0);
        const FVM_Value inputs[] = {url, arg};
        const unsigned long pending = trace.serial;
        expect(fvm_object_call(context, trace.receiver, "loadSound", 2, inputs, &result) == FVM_OK &&
            pending == trace.serial, "audio callback cannot replace the borrowed progressive source");
        expect(fvm_avm1_data_update(context, trace.receiver, pending, FVM_AVM1_DATA_FAILED, 0, 0) ==
            FVM_INVALID_ARGUMENT, "audio callback cannot consume a terminal response reentrantly");
        streamed_pcm(*request, trace);
        request->outcome = FVM_SCRIPT_SOUND_PENDING;
        return FVM_OK;
    }
    FVM_SWFSoundVoice *voice = 0;
    expect(fvm_script_sound_open(context, request, 1, &voice) == FVM_OUT_OF_MEMORY && !voice,
        "host budget prevents PCM ownership transfer");
    expect(fvm_script_sound_open(context, request, 65536, &voice) == FVM_OK && voice,
        "PCM copied to native voice");
    const mp3_fixture::Fixture &fixture = *trace.fixture;
    FVM_SWFSoundVoiceInfo info;
    info.struct_size = sizeof(info);
    expect(fvm_swf_sound_voice_info(voice, &info) == FVM_OK && info.sample_rate == fixture.rate &&
        info.channels == fixture.channels && info.source_first == trace.first &&
        info.frames_per_play == fixture.frames - trace.first && info.play_count == trace.plays, "selected MP3 geometry");
    fvm_detail::vector<short> pcm(info.frames_per_play * fixture.channels);
    size_t read = 0;
    expect(fvm_swf_sound_voice_read(voice, info.frames_per_play, pcm.begin(), pcm.size(), &read) == FVM_OK &&
        read == pcm.size(), "all PCM frames");
    fvm_swf_sound_voice_close(voice);
    for (size_t i = 0; i < sizeof(mp3_fixture::positions) / sizeof(*mp3_fixture::positions); ++i)
    {
        if (mp3_fixture::positions[i] < trace.first)
        {
            continue;
        }
        for (unsigned int channel = 0; channel < fixture.channels; ++channel)
        {
            const size_t sample = (mp3_fixture::positions[i] - trace.first) * fixture.channels + channel;
            expect(std::labs(static_cast<long>(pcm[sample]) - fixture.golden[i * fixture.channels + channel]) <= 2,
                "decoded sample agrees with original MP3 fixture");
        }
    }
    ++trace.starts;
    request->outcome = FVM_SCRIPT_SOUND_PENDING;
    return FVM_OK;
}


/* [GC:] EN: Record the Boolean result from Sound.onLoad on the correct owner.
 * RU: Записать логический результат Sound.onLoad в потоке владельца. */
FVM_Result on_load(FVM_Context *, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *raw)
{
    Trace &trace = *static_cast<Trace *>(raw);
    expect(argc == 1 && argv[0].type == FVM_VALUE_BOOLEAN, "Sound.onLoad(Boolean)");
    ++trace.loads;
    trace.loaded = argv[0].boolean != 0;
    return FVM_OK;
}


/* [GC:] EN: Record one native voice completion. / RU: Записать завершение одного голоса. */
FVM_Result on_complete(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *raw)
{
    ++static_cast<Trace *>(raw)->completions;
    return FVM_OK;
}


/* EN: Prepend optional file metadata to the analytical MP3 audio. A legacy
 * trailer tests packet-boundary handling and does not add decoded samples.
 * RU: Добавить файловые метаданные перед MP3 и подвал после него.
 * Эти байты не должны добавлять сэмплы. */
Bytes source(const mp3_fixture::Fixture &fixture)
{
    const unsigned char id3v2[] = {'I','D','3',4,0,0x10,0,0,0,0,'3','D','I',4,0,0x10,0,0,0,0};
    Bytes result;
    result.assign(id3v2, id3v2 + sizeof(id3v2));
    for (size_t i = 0; i < fixture.size; ++i)
    {
        result.push_back(fixture.data[i]);
    }
    result.push_back('T');
    result.push_back('A');
    result.push_back('G');
    for (size_t i = 3; i < 128; ++i)
    {
        result.push_back(0);
    }
    return result;
}


/* EN: Push a string, integer, or Boolean directly using the AVM1 byte wire.
 * RU: Передать строку, целое или логическое значение в байткод AVM1. */
void push_text(Bytes &code, const char *value)
{
    code.push_back(0x96);
    word(code, std::strlen(value) + 2);
    code.push_back(0);
    for (; *value; ++value)
    {
        code.push_back(static_cast<unsigned char>(*value));
    }
    code.push_back(0);
}


/* EN: Emit an integer push. / RU: Записать операцию передачи целого. */
void push_number(Bytes &code, unsigned int value)
{
    code.push_back(0x96);
    word(code, 5);
    code.push_back(7);
    integer(code, value);
}


/* EN: Build and execute the public method call in the current AVM1 mode.
 * RU: Сформировать и исполнить вызов публичного метода в текущем режиме AVM1. */
void invoke(FVM_Context *context, const char *method, bool is_load, bool autoplay, unsigned int plays = 0)
{
    Bytes code;
    if (is_load)
    {
        code.push_back(0x96);
        word(code, 2);
        code.push_back(5);
        code.push_back(autoplay);
        push_text(code, "tone.mp3");
    }
    if (plays)
    {
        push_number(code, plays);
        code.push_back(0x96);
        word(code, 5);
        code.push_back(1);
        integer(code, 0x3d000000UL); /* IEEE-754 single precision 1/32 second. */
    }
    push_number(code, is_load || plays ? 2 : 0);
    push_text(code, "speaker");
    code.push_back(0x1c);
    push_text(code, method);
    code.push_back(0x52);
    code.push_back(0x17);
    code.push_back(0);
    expect(fvm_avm1_execute(context, code.begin(), code.size()) == FVM_OK, method);
}


/* EN: Read a byte counter without changing playback. / RU: Прочитать счётчик без запуска. */
double count(FVM_Context *context, FVM_Object *object, const char *method)
{
    FVM_Value result;
    expect(fvm_object_call(context, object, method, 0, 0, &result) == FVM_OK && result.type == FVM_VALUE_NUMBER,
        method);
    return result.number;
}


/* EN: Prove each fixture through the real AVM1 dispatch and owner data phases.
 * RU: Проверить фикстуры через AVM1 и фазы передачи данных в потоке владельца. */
void verify(FVM_Context *context, FVM_Object *sound, Trace &trace, const mp3_fixture::Fixture &fixture)
{
    trace.fixture = &fixture;
    trace.loads = trace.starts = trace.stops = trace.completions = 0;
    Bytes bytes = source(fixture);
    invoke(context, "loadSound", true, false);
    expect(!trace.requested_stream && fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_CHUNK,
        bytes.begin(), 3) == FVM_INVALID_ARGUMENT, "event Sound accepts only the completed body");
    const unsigned long obsolete = trace.serial;
    invoke(context, "loadSound", true, false);
    expect(trace.serial != obsolete && fvm_avm1_data_update(context, sound, obsolete, FVM_AVM1_DATA_COMPLETE,
        bytes.begin(), bytes.size()) == FVM_NOT_FOUND, "superseded response is fenced");
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_PROGRESS, 0, 21) == FVM_OK &&
        count(context, sound, "getBytesLoaded") == 21 && count(context, sound, "getBytesTotal") == 0,
        "partial byte count before completion");
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_COMPLETE, bytes.begin(), bytes.size()) ==
        FVM_OK && trace.loads == 1 && trace.loaded && !trace.starts &&
        count(context, sound, "getBytesTotal") == bytes.size(), "load file without autoplay");
    FVM_Value duration;
    expect(fvm_object_get(context, sound, "duration", &duration) == FVM_OK && duration.type == FVM_VALUE_NUMBER &&
        duration.number == std::floor(1000.0 * fixture.frames / fixture.rate + 0.5), "exact native duration");
    trace.first = fixture.rate / 32;
    trace.plays = 2;
    invoke(context, "start", false, false, trace.plays);
    expect(trace.starts == 1 && fvm_script_sound_poll(context) == FVM_OK && trace.completions == 1,
        "explicit start and natural completion");
    const unsigned int prior_stops = trace.stops;
    invoke(context, "stop", false, false);
    expect(trace.stops == prior_stops + 1, "external stop dispatch");

    trace.first = 0;
    trace.plays = 1;
    invoke(context, "loadSound", true, true);
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_COMPLETE, fixture.data, fixture.size) ==
        FVM_OK && trace.loads == 2 && trace.loaded && trace.starts == 2, "autoplay starts one decoded voice");
    expect(fvm_script_sound_poll(context) == FVM_OK && trace.completions == 2, "autoplay completion");
    invoke(context, "loadSound", true, false);
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_COMPLETE, fixture.data, fixture.size - 1) ==
        FVM_OK && trace.loads == 3 && !trace.loaded && trace.starts == 2, "reject truncated final MPEG packet");
    invoke(context, "loadSound", true, true);
    invoke(context, "stop", false, false);
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_COMPLETE, fixture.data, fixture.size) ==
        FVM_OK && trace.loads == 4 && trace.loaded && trace.starts == 2, "stop during download cancels autoplay");
}


/* EN: Fragment the same source around metadata and MPEG headers; exercise completion, stop,
 * replaced serials, rejected terminal data and an early audible position.
 * RU: Разделить тот же источник по метаданным и заголовкам MPEG, проверить завершение,
 * остановку, заменённые serial, повреждённое завершение и раннюю позицию звука. */
void verify_progressive(FVM_Context *context, FVM_Object *sound, Trace &trace, const mp3_fixture::Fixture &fixture)
{
    trace.fixture = &fixture;
    trace.loads = trace.starts = trace.stops = trace.completions = trace.appends = 0;
    const Bytes bytes = source(fixture);
    invoke(context, "loadSound", true, true);
    expect(trace.requested_stream, "streaming Sound requested body chunks");
    const size_t first_part = 7;
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_CHUNK, bytes.begin(), first_part) ==
        FVM_OK && !trace.starts, "split ID3 header cannot start audio");
    const size_t cutoff = bytes.size() - 138;
    for (size_t at = first_part; at < cutoff;)
    {
        const size_t count = cutoff - at < 41 ? cutoff - at : 41;
        expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_CHUNK, bytes.begin() + at, count) ==
            FVM_OK, "split MPEG packet delivery");
        at += count;
    }
    expect(trace.starts == 1 && trace.stream_open && trace.streamed && trace.streamed < fixture.frames &&
        !trace.loads && !trace.completions && count(context, sound, "getBytesLoaded") == cutoff &&
        count(context, sound, "getBytesTotal") == 0, "PCM arrives before terminal bytes");
    for (unsigned int i = 0; i < 2; ++i)
    {
        expect(fvm_script_sound_poll(context) == FVM_OK && !trace.completions, "no completion while still downloading");
    }
    FVM_Value position;
    expect(fvm_object_get(context, sound, "position", &position) == FVM_OK &&
        position.type == FVM_VALUE_NUMBER && position.number > 0, "read the progressive voice position");
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_COMPLETE, bytes.begin(), bytes.size()) ==
        FVM_OK && trace.loads == 1 && trace.loaded && trace.appends && trace.starts == 1 &&
        !trace.stream_open && trace.streamed == fixture.frames, "complete repeated body with one sealed voice");
    expect(fvm_script_sound_poll(context) == FVM_OK && fvm_script_sound_poll(context) == FVM_OK &&
        trace.completions == 1, "one natural completion after EOF");

    invoke(context, "loadSound", true, true);
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_CHUNK, bytes.begin(), cutoff) == FVM_OK &&
        trace.stream_open, "start a second progressive load");
    const unsigned int appends = trace.appends;
    invoke(context, "stop", false, false);
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_COMPLETE, bytes.begin(), bytes.size()) ==
        FVM_OK && trace.loads == 2 && trace.loaded && trace.starts == 2 && trace.appends == appends &&
        fvm_script_sound_poll(context) == FVM_OK && trace.completions == 1, "stop keeps data and suppresses completion");

    invoke(context, "loadSound", true, true);
    const unsigned long stale = trace.serial;
    expect(fvm_avm1_data_update(context, sound, stale, FVM_AVM1_DATA_CHUNK, bytes.begin(), cutoff) == FVM_OK &&
        trace.stream_open, "start a load to be replaced");
    invoke(context, "loadSound", true, true);
    expect(fvm_avm1_data_update(context, sound, stale, FVM_AVM1_DATA_CHUNK, bytes.begin() + cutoff, 5) ==
        FVM_NOT_FOUND && !trace.stream_open, "replaced serial cannot append or keep its voice");
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_CHUNK, bytes.begin(), cutoff) == FVM_OK &&
        trace.stream_open, "start the replacement source");
    Bytes corrupt(bytes);
    corrupt[0] = 0;
    expect(fvm_avm1_data_update(context, sound, trace.serial, FVM_AVM1_DATA_COMPLETE, corrupt.begin(), corrupt.size()) ==
        FVM_OK && trace.loads == 3 && !trace.loaded && trace.stopped && !trace.stream_open &&
        fvm_script_sound_poll(context) == FVM_OK && trace.completions == 1,
        "mismatched terminal bytes fail and cancel audio without natural completion");
}
}


/* EN: Run the sound tests in the interpreter and, when available, emitted JIT.
 * RU: Выполнить проверку звука в интерпретаторе и при доступности в JIT. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "runtime");
    for (unsigned int native = 0; native <= static_cast<unsigned int>(fvm_jit_available() != 0); ++native)
    {
        FVM_Context *context = 0;
        const Bytes swf = movie(Bytes(), 8);
        expect(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
            fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK &&
            fvm_execution_set_mode(context, native ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER, 0) == FVM_OK,
            "loaded AVM1 execution context");
        FVM_Object *sound = 0;
        Trace trace = {};
        expect(fvm_construct(context, "Sound", 0, 0, &sound) == FVM_OK && fvm_gc_pin(context, sound) == FVM_OK &&
            fvm_object_define_method_rooted(context, sound, "onLoad", on_load, &trace, 0) == FVM_OK &&
            fvm_object_define_method_rooted(context, sound, "onSoundComplete", on_complete, &trace, 0) == FVM_OK &&
            fvm_avm1_set_data_request_ex(context, acquire, &trace) == FVM_OK &&
            fvm_script_sound_set_callback(context, mixer, &trace) == FVM_OK, "install external Sound test hooks");
        trace.receiver = sound;
        FVM_Value receiver;
        fvm_value_undefined(&receiver);
        receiver.type = FVM_VALUE_OBJECT;
        receiver.object = sound;
        expect(fvm_set_global(context, "speaker", &receiver) == FVM_OK, "bind Sound receiver");
        for (size_t i = 0; i < sizeof(mp3_fixture::fixtures) / sizeof(*mp3_fixture::fixtures); ++i)
        {
            verify(context, sound, trace, mp3_fixture::fixtures[i]);
            verify_progressive(context, sound, trace, mp3_fixture::fixtures[i]);
        }
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        expect(fvm_execution_get_stats(context, &stats) == FVM_OK && (stats.native_entries != 0) == (native != 0),
            "exercise actual execution mode");
        fvm_gc_unpin(context, sound);
        fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);
}

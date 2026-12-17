/* Copyright (c) 2026 bhgv
 * EN: Feed an independent MP3 fixture to AS3 and check native mixed PCM before and after each stop.
 * RU: Передать независимый MP3 AS3 и сверить смешанный PCM до и после каждой остановки.
 */
#include "../avm2_fixture.hpp"
#include "../swf_mp3_fixture.hpp"
#include "../../src/swf/script_sound.h"
#include "flashvm/audio_stop.h"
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


/* EN: Own the mixer and retain the sequence of accepted Sound GETs.
 * RU: Владеть микшером и удерживать последовательность принятых GET Sound. */
struct Host
{
    FVM_SWFSoundMixer *local; /* Isolated stereo voice receiving parent and child routing. */
    unsigned int routes;      /* Verified clip updates. */
    FVM_SWFSoundMixer *mixer; /* Owned PCM voices. */
    FVM_Object *sounds[2];   /* Host pins released after context completion. */
    unsigned long serial[2]; /* Exact tickets issued by the VM. */
    unsigned int requests;   /* Number of accepted GETs. */
    unsigned int starts;     /* Number of decoded voices admitted by the mixer. */
    unsigned int stops;      /* Individual SoundChannel stops. */
    unsigned int stop_all;   /* Calls to the explicit host stop binding. */
};


/* [GC:] EN: Retain the expected Sound receiver until the host delivers or rejects its result.
 * RU: Удержать проверенный Sound, пока хост не доставит или не отклонит результат. */
FVM_Result acquire(FVM_Context *context, FVM_Object *object, const FVM_AVM1DataRequestInfo *info,
                   unsigned long serial, void *userdata)
{
    Host &host = *static_cast<Host *>(userdata);
    if (host.requests >= 2 || !serial || info->method != FVM_AVM1_DATA_GET)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const char *path = host.requests ? "cancel.mp3" : "tone.mp3";
    if (info->url_size != std::strlen(path) || std::memcmp(info->url, path, info->url_size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result result = fvm_gc_pin(context, object);
    if (result == FVM_OK)
    {
        host.sounds[host.requests] = object;
        host.serial[host.requests++] = serial;
    }
    return result;
}


/* EN: Submit a stereo voice at the button's scope, then verify the next sample
 * of that same voice after changing only the parent Sprite.
 * RU: Запустить стереоголос кнопки и проверить следующий отсчёт того же
 * голоса после изменения только родительского Sprite. */
FVM_Result route_sample(FVM_Context *context, Host &host, FVM_ScriptSoundRequest &command)
{
    if (!command.scope || host.routes > 1 || command.routing_count != host.routes + 1)
    {
        return FVM_ERROR;
    }
    FVM_Result result = FVM_OK;
    if (!host.routes)
    {
        const short pcm[] = {1024, 512, 1024, 512, 1024, 512, 1024, 512};
        FVM_ScriptSoundRequest start = command;
        start.operation = FVM_SCRIPT_SOUND_START;
        start.instance = 1;
        start.plays = 1;
        start.pcm_rate = 44100;
        start.pcm_channels = 2;
        start.pcm_frames = 4;
        start.pcm = pcm;
        FVM_SWFSoundVoice *voice = 0;
        result = fvm_script_sound_open(context, &start, 65536, &voice);
        if (result == FVM_OK)
        {
            result = fvm_swf_sound_mixer_submit_prepared(host.local, &voice);
        }
        if (voice)
        {
            fvm_swf_sound_voice_close(voice);
        }
    }
    else
    {
        result = fvm_script_sound_mixer_control(host.local, &command);
    }
    short sample[2] = {};
    size_t written = 0;
    if (result != FVM_OK || fvm_swf_sound_mixer_read(host.local, 1, sample, 2, &written) != FVM_OK ||
        written != 2 || sample[0] != (host.routes ? 216 : 576) || sample[1] != (host.routes ? 72 : 192))
    {
        std::fprintf(stderr, "Clip update %u yielded %d %d\n", host.routes, sample[0], sample[1]);
        return FVM_ERROR;
    }
    ++host.routes;
    return FVM_OK;
}


/* EN: Validate PCM geometry, transfer a native voice, or delegate its live control.
 * RU: Сверить параметры PCM, передать нативный голос либо выполнить его управление. */
FVM_Result audio(FVM_Context *context, FVM_Object *, FVM_ScriptSoundRequest *command, void *userdata)
{
    Host &host = *static_cast<Host *>(userdata);
    if (command->operation == FVM_SCRIPT_SOUND_TRANSFORM && command->scope)
    {
        return route_sample(context, host, *command);
    }
    if (command->operation == FVM_SCRIPT_SOUND_START)
    {
        const mp3_fixture::Fixture &file = mp3_fixture::fixtures[0];
        if (!command->pcm || command->pcm_rate != file.rate || command->pcm_frames != file.frames ||
            command->pcm_channels != file.channels || !command->instance)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_SWFSoundVoice *voice = 0;
        FVM_Result result = fvm_script_sound_open(context, command, 65536, &voice);
        if (result == FVM_OK)
        {
            result = fvm_swf_sound_mixer_submit_prepared(host.mixer, &voice);
        }
        if (voice)
        {
            fvm_swf_sound_voice_close(voice);
        }
        if (result == FVM_OK)
        {
            ++host.starts;
            command->outcome = FVM_SCRIPT_SOUND_PENDING;
        }
        return result;
    }
    if (command->operation == FVM_SCRIPT_SOUND_STOP && command->instance)
    {
        ++host.stops;
    }
    return fvm_script_sound_mixer_control(host.mixer, command);
}


/* EN: Stop all prepared voices through the real owner stop registration.
 * RU: Остановить все готовые голоса через штатную регистрацию остановки. */
FVM_Result stop_all(void *userdata)
{
    Host &host = *static_cast<Host *>(userdata);
    ++host.stop_all;
    return fvm_swf_sound_mixer_stop_all(host.mixer);
}


/* EN: Read a short mono block and check sound or silence independently of ActionScript.
 * RU: Прочитать короткий моноблок и проверить наличие звука независимо от ActionScript. */
bool mixed(Host &host, bool audible)
{
    short samples[256];
    size_t written = 0;
    if (fvm_swf_sound_mixer_read(host.mixer, 256, samples, 256, &written) != FVM_OK || written != 256)
    {
        return false;
    }
    for (size_t i = 0; i < written; ++i)
    {
        if (samples[i])
        {
            return audible;
        }
    }
    return !audible;
}


/* EN: Drive the cancellation, decode and two stop phases on one VM engine.
 * RU: Выполнить отмену, декодирование и две фазы остановки в одном движке VM. */
enum MetadataFixture
{
    TaggedV23,       /* Classic sizes and UTF-16 BOM. */
    TaggedV24,       /* Synchsafe sizes and ID3v2.4 year. */
    TaggedV1,        /* Fixed trailer and ID3v1.1 track. */
    Untagged,        /* Valid audio without metadata. */
    MalformedFrame,  /* Valid tag boundary despite a frame claiming a larger size. */
    ForeignResponse, /* Tagged MP3 fetched after an external redirect. */
    MissingLocation  /* Tagged MP3 delivered without confirmed response provenance. */
};


/* EN: Prepend independent ID3v2.3 text frames to the fixture without changing MPEG bytes.
 * RU: Добавить независимые кадры ID3v2.3 перед байтами MPEG без их изменения. */
Bytes tagged(const mp3_fixture::Fixture &file, MetadataFixture kind)
{
    unsigned char metadata[] = {
        'I', 'D', '3', 3, 0, 0, 0, 0, 0, 82,
        'T', 'I', 'T', '2', 0, 0, 0, 5, 0, 0, 3, 'T', 'o', 'n', 'e',
        'T', 'P', 'E', '1', 0, 0, 0, 9, 0, 0, 1, 0xff, 0xfe, 0x16, 0x04, 0x43, 0x04, 0, 0,
        'T', 'A', 'L', 'B', 0, 0, 0, 5, 0, 0, 0, 'T', 'e', 's', 't',
        'T', 'R', 'C', 'K', 0, 0, 0, 2, 0, 0, 0, '7',
        'C', 'O', 'M', 'M', 0, 0, 0, 11, 0, 0, 3, 'e', 'n', 'g', 'l', 'a', 'b', 0, 'y', 'e', 's'
    };
    Bytes out;
    if (kind == TaggedV1 || kind == Untagged)
    {
        out.insert(out.end(), file.data, file.data + file.size);
        if (kind == TaggedV1)
        {
            unsigned char tail[128] = {};
            std::memcpy(tail, "TAGOld Song", 11);
            std::memcpy(tail + 33, "Reader", 6);
            std::memcpy(tail + 63, "Record", 6);
            std::memcpy(tail + 93, "1999", 4);
            std::memcpy(tail + 97, "memo", 4);
            tail[126] = 217;
            tail[127] = 255;
            out.insert(out.end(), tail, tail + sizeof(tail));
        }
        return out;
    }
    if (kind == TaggedV24)
    {
        metadata[3] = 4;
        const unsigned int body = metadata[9] + 140 + 15;
        metadata[8] = static_cast<unsigned char>(body >> 7);
        metadata[9] = static_cast<unsigned char>(body & 127);
    }
    if (kind == MalformedFrame)
    {
        metadata[17] = 127;
    }
    out.insert(out.end(), metadata, metadata + sizeof(metadata));
    if (kind == TaggedV24)
    {
        const unsigned char user_frame[140] = {'T', 'X', 'X', 'X', 0, 0, 1, 2, 0, 0};
        const unsigned char year[] = {'T', 'D', 'R', 'C', 0, 0, 0, 5, 0, 0, 3, '2', '0', '0', '7'};
        out.insert(out.end(), user_frame, user_frame + sizeof(user_frame));
        out.insert(out.end(), year, year + sizeof(year));
    }
    out.insert(out.end(), file.data, file.data + file.size);
    return out;
}


bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, MetadataFixture kind)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Host host = {};
    FVM_AudioStopBinding *binding = 0;
    const mp3_fixture::Fixture &file = mp3_fixture::fixtures[0];
    FVM_Result result = fvm_swf_sound_mixer_create(file.rate, file.channels, 4, &host.mixer);
    if (result == FVM_OK)
    {
        result = fvm_swf_sound_mixer_create(44100, 2, 1, &host.local);
    }
    if (result == FVM_OK)
    {
        result = fvm_load_memory(context, &image[0], image.size());
    }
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
        result = fvm_script_sound_set_streaming_callback(context, audio, &host);
    }
    if (result == FVM_OK)
    {
        result = fvm_audio_stop_binding_create(context, stop_all, &host, &binding);
    }
    if (result == FVM_OK)
    {
        result = fvm_execution_set_mode(context, mode, 0);
    }
    Trace output;
    output.image = &image;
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
    if (result == FVM_OK && (host.requests != 2 || fvm_avm1_data_update(context, host.sounds[1], host.serial[1],
        FVM_AVM1_DATA_COMPLETE, file.data, file.size) != FVM_NOT_FOUND))
    {
        result = FVM_ERROR;
    }
    if (result == FVM_OK)
    {
        const Bytes bytes = tagged(file, kind);
        if (kind != MissingLocation)
        {
            const char *location = kind == ForeignResponse ? "https://audio.example/tone.mp3" :
                kind == TaggedV24 ? "../fixtures/tone.mp3" : "/fixtures/tone.mp3";
            result = fvm_avm1_data_update(context, host.sounds[0], host.serial[0], FVM_AVM1_DATA_FINAL_URL,
                                        location, std::strlen(location));
        }
        if (result == FVM_OK)
        {
            result = fvm_avm1_data_update(context, host.sounds[0], host.serial[0], FVM_AVM1_DATA_COMPLETE,
                                        &bytes[0], bytes.size());
        }
    }
    for (unsigned int step = 0; step < 2 && result == FVM_OK; ++step)
    {
        result = mixed(host, step == 0) ? fvm_movieclip_advance(context, output.root, 1) : FVM_ERROR;
    }
    const char *const startup[] = {"local defaults 1 1", "local routing 0.375 0.5 0.25 -0.125",
        "local rejected 2007 0.375", "master default 1 1 1", "master initial 0.5", "id3 pending true",
        "audio pending true tone.mp3 0 true", "audio cancelled false 2029"};
    std::vector<std::string> expected(startup, startup + sizeof(startup) / sizeof(*startup));
    if (kind == TaggedV23 || kind == TaggedV24 || kind == TaggedV1)
    {
        expected.push_back(kind == TaggedV23 ? "id3 true Tone Жу Test null 7 yes true" :
            kind == TaggedV24 ? "id3 true Tone Жу Test 2007 7 yes true" :
            "id3 true Old Song Reader Record 1999 217 memo true");
        expected.push_back("id3 aliases true true true");
        expected.push_back("audio metadata true");
    }
    else
    {
        expected.push_back(kind == ForeignResponse || kind == MissingLocation ?
            "audio metadata denied 2122" : "audio metadata false");
    }
    const char *const playback[] = {
        "audio loaded true true true false tone.mp3", "voices true 0.5 1", "voice transform 0.75 0.25 0",
        "voice position true true", "voice peaks true true true true", "master mute 0 0", "voice stopped true true",
        "voice silent true true true"};
    expected.insert(expected.end(), playback, playback + sizeof(playback) / sizeof(*playback));
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool passed = result == FVM_OK && host.routes == 2 && host.starts == 2 && host.stops == 1 && host.stop_all == 1 &&
        mixed(host, false) && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
         stats.interpreter_entries && !stats.native_entries);
    if (!passed)
    {
        std::fprintf(stderr, "Player 9 audio mode %d, metadata %d, status %d, requests %u, starts %u, stops %u, stopAll %u\n",
            mode, kind, result, host.requests, host.starts, host.stops, host.stop_all);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    for (unsigned int i = 0; i < host.requests; ++i)
    {
        fvm_gc_unpin(context, host.sounds[i]);
    }
    fvm_context_destroy(context);
    if (host.local)
    {
        fvm_swf_sound_mixer_close(host.local);
    }
    if (host.mixer)
    {
        fvm_swf_sound_mixer_close(host.mixer);
    }
    return passed;
}
}


/* EN: Load the selected Flex variant and drive both VM modes.
 * RU: Загрузить выбранную сборку Flex и проверить оба режима VM. */
int main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[1], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes image(start, (std::istreambuf_iterator<char>()));
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!input || image.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const MetadataFixture cases[] = {TaggedV23, TaggedV24, TaggedV1, Untagged, MalformedFrame, ForeignResponse, MissingLocation};
    bool passed = true;
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
    {
        const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image, cases[i]);
        const bool compiled = !fvm_jit_available() || verify(runtime, FVM_EXECUTION_JIT, image, cases[i]);
        passed = passed && interpreted && compiled;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}

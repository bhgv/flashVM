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


/* EN: Validate PCM geometry, transfer a native voice, or delegate its live control.
 * RU: Сверить параметры PCM, передать нативный голос либо выполнить его управление. */
FVM_Result audio(FVM_Context *context, FVM_Object *, FVM_ScriptSoundRequest *command, void *userdata)
{
    Host &host = *static_cast<Host *>(userdata);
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
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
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
        result = fvm_avm1_data_update(context, host.sounds[0], host.serial[0], FVM_AVM1_DATA_COMPLETE, file.data, file.size);
    }
    for (unsigned int step = 0; step < 2 && result == FVM_OK; ++step)
    {
        result = mixed(host, step == 0) ? fvm_movieclip_advance(context, output.root, 1) : FVM_ERROR;
    }
    const char *const expected[] = {"master default 1 1 1", "master initial 0.5", "audio pending true tone.mp3 0 true", "audio cancelled false 2029",
        "audio loaded true true true false tone.mp3", "voices true 0.5 1", "voice transform 0.75 0.25 0",
        "voice position true true", "voice peaks true true true true", "master mute 0 0", "voice stopped true true",
        "voice silent true true true"};
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool passed = result == FVM_OK && host.starts == 2 && host.stops == 1 && host.stop_all == 1 &&
        mixed(host, false) && output.lines == std::vector<std::string>(expected, expected + sizeof(expected) / sizeof(*expected)) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
         stats.interpreter_entries && !stats.native_entries);
    if (!passed)
    {
        std::fprintf(stderr, "Player 9 audio mode %d status %d, requests %u, starts %u, stops %u, stopAll %u\n",
            mode, result, host.requests, host.starts, host.stops, host.stop_all);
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
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image);
    const bool compiled = !fvm_jit_available() || verify(runtime, FVM_EXECUTION_JIT, image);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}

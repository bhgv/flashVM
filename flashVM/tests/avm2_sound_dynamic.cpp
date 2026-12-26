/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise the owner-thread dynamic Sound path with a real native mixer.
 * RU: Проверить динамический Sound потока VM на настоящем нативном микшере.
 */
#include "avm2_fixture.hpp"
#include "../src/swf/script_sound.h"
#include "flashvm/gc.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
const size_t Budget = 1024 * 1024; /* EN/RU: Mixer PCM limit / Лимит PCM. */
enum Scenario { Stress, Tutorial, Gate, BadBlock }; /* EN/RU: Fixed source profiles / Профили исходников. */
const size_t Quantum = 1024; /* EN/RU: Artificial mixer pump frames / Кадры тестового микшера. */


/* EN: One active tracked native voice plus independent block counts.
 * RU: Один отслеживаемый голос и независимые счётчики блоков. */
struct Host
{
    Scenario scenario; /* EN/RU: Independent PCM oracle / Эталон PCM. */
    FVM_SWFSoundMixer *mixer; /* Owned mixer / Владеющий микшер. */
    unsigned long instance; /* Active voice or zero / Активный голос или ноль. */
    unsigned long ticket; /* Expected poll identity / Метка опроса. */
    size_t starts; /* Valid starts / Успешные запуски. */
    size_t appends; /* Valid appended blocks / Добавленные блоки. */
    size_t stops; /* Native STOP requests / Запросы STOP. */
    size_t first_frames; /* Original audible first block / Первый слышимый блок. */
    size_t tail_frames; /* Original audible tail / Слышимый конец. */
};


/* EN: Inspect each complete block before the host makes its native copy.
 * RU: Проверить каждый полный блок перед созданием нативной копии. */
bool samples(const FVM_ScriptSoundRequest &request, size_t frames, short left, short right, bool calibration)
{
    if (!request.pcm || request.pcm_frames != frames || request.pcm_rate != 44100 ||
        request.pcm_channels != 2 || !request.compact_pcm)
    {
        return false;
    }
    for (size_t i = 0; i < frames; ++i)
    {
        const short l = calibration ? (i % 64 < 32 ? 4096 : -4096) : left;
        const short r = calibration ? l : right;
        if (request.pcm[2 * i] != l || request.pcm[2 * i + 1] != r)
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Owner-only host adapter, using native PCM adoption, append and poll.
 * RU: Адаптер потока владельца, использующий нативный PCM, append и опрос. */
FVM_Result mixer_request(FVM_Context *context, FVM_Object *, FVM_ScriptSoundRequest *request, void *raw)
{
    Host &host = *static_cast<Host *>(raw);
    if (request->operation == FVM_SCRIPT_SOUND_START)
    {
        if (host.instance || host.starts >= 2 || !request->stream_open ||
            !samples(*request, 4096, host.starts ? 0 : 8192, host.starts ? 0 : -16384, host.scenario == Tutorial))
        {
            return FVM_ERROR;
        }
        FVM_SWFSoundVoice *voice = 0;
        FVM_Result result = fvm_script_sound_open(context, request, Budget, &voice);
        if (result == FVM_OK)
        {
            result = fvm_swf_sound_mixer_submit_prepared_bounded(host.mixer, &voice, Budget);
        }
        fvm_swf_sound_voice_close(voice);
        if (result == FVM_OK)
        {
            host.instance = request->instance;
            host.ticket = request->ticket;
            request->outcome = FVM_SCRIPT_SOUND_PENDING;
            ++host.starts;
        }
        return result;
    }
    if (request->operation == FVM_SCRIPT_SOUND_APPEND)
    {
        if (host.instance != request->instance || host.appends || request->stream_open ||
            !samples(*request, 32, -8192, 16384, host.scenario == Tutorial))
        {
            return FVM_ERROR;
        }
        ++host.appends;
        return fvm_script_sound_mixer_append(host.mixer, request, Budget);
    }
    if (request->operation == FVM_SCRIPT_SOUND_POLL)
    {
        if (host.instance != request->instance || host.ticket != request->ticket)
        {
            return FVM_OK;
        }
        size_t active = 0;
        const FVM_Result result = fvm_swf_sound_mixer_active_frames(host.mixer, Quantum, &active);
        if (result != FVM_OK)
        {
            return result;
        }
        if (active || fvm_script_sound_mixer_stream_active(host.mixer, host.instance))
        {
            request->outcome = FVM_SCRIPT_SOUND_PENDING;
        }
        else
        {
            request->outcome = FVM_SCRIPT_SOUND_COMPLETE;
            host.instance = 0;
        }
        return FVM_OK;
    }
    if (request->operation == FVM_SCRIPT_SOUND_STOP)
    {
        ++host.stops;
        if (host.instance == request->instance)
        {
            host.instance = 0;
        }
    }
    return fvm_script_sound_mixer_control(host.mixer, request);
}


/* EN: Pump PCM and count nonzero frames in order; fail on mixed or shifted data.
 * RU: Смешать PCM и считать ненулевые кадры по порядку, проверить значения. */
FVM_Result pump(Host &host)
{
    short pcm[Quantum * 2];
    size_t written = 0;
    FVM_Result result = fvm_swf_sound_mixer_read(host.mixer, Quantum, pcm, Quantum * 2, &written);
    if (result != FVM_OK || written != Quantum * 2)
    {
        return FVM_ERROR;
    }
    for (size_t i = 0; i < written; i += 2)
    {
        if (host.scenario == Tutorial)
        {
            const size_t count = host.first_frames + host.tail_frames;
            const short expected = count % 64 < 32 ? 4096 : -4096;
            if (count < 4128 && pcm[i] == expected && pcm[i + 1] == expected)
            {
                if (host.first_frames < 4096)
                {
                    ++host.first_frames;
                }
                else
                {
                    ++host.tail_frames;
                }
            }
            else if (pcm[i] || pcm[i + 1])
            {
                return FVM_ERROR;
            }
        }
        else if (pcm[i] == 8192 && pcm[i + 1] == -16384 && !host.tail_frames)
        {
            ++host.first_frames;
        }
        else if (pcm[i] == -8192 && pcm[i + 1] == 16384 && host.first_frames == 4096)
        {
            ++host.tail_frames;
        }
        else if (pcm[i] || pcm[i + 1])
        {
            return FVM_ERROR;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Run one engine, GC before every owner poll and drain native PCM.
 * RU: Запустить движок, собирать мусор до каждого опроса, вычитывать PCM. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
            const std::vector<std::string> &expected, Scenario scenario)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Host host = {};
    host.scenario = scenario;
    Trace output;
    output.image = &image;
    FVM_SWFSoundMixerConfig config = {sizeof(config), 44100, 2, 4, 0};
    FVM_Result result = fvm_swf_sound_mixer_create_configured(&config, &host.mixer);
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
        result = scenario == Gate && image[3] >= 10 ?
            fvm_script_sound_set_callback(context, mixer_request, &host) :
            fvm_script_sound_set_streaming_callback(context, mixer_request, &host);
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
    for (size_t i = 0; i < 20 && result == FVM_OK; ++i)
    {
        unsigned long reclaimed = 0;
        result = fvm_gc_collect(context, &reclaimed);
        if (result == FVM_OK)
        {
            result = fvm_script_sound_poll(context);
        }
        if (result == FVM_OK)
        {
            result = pump(host);
        }
    }
    const bool owner_status = scenario == BadBlock ?
        result == FVM_INVALID_ARGUMENT && fvm_script_sound_poll(context) == FVM_OK : result == FVM_OK;
    FVM_ExecutionStats stats = {};
    stats.struct_size = sizeof(stats);
    const bool geometry = scenario == Gate ?
        !host.starts && !host.appends && !host.stops && !host.first_frames && !host.tail_frames :
        scenario == BadBlock ? host.starts == 1 && !host.appends && host.stops == 1 &&
            host.first_frames >= 2048 && host.first_frames < 4096 && !host.tail_frames :
        host.starts == (scenario == Tutorial ? 1U : 2U) && host.appends == 1 &&
        host.stops == (scenario == Tutorial ? 0U : 2U) &&
        host.first_frames == 4096 && host.tail_frames == 32;
    const bool passed = owner_status && output.lines == expected && geometry && !host.instance &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
         stats.interpreter_entries && !stats.native_entries && !stats.fallbacks);
    std::printf("Sound dynamic mode=%s status=%d starts=%lu appends=%lu stops=%lu PCM=%lu/%lu native=%lu interpreter=%lu fallback=%lu\n",
        mode == FVM_EXECUTION_JIT ? "jit" : "interpreter", result, static_cast<unsigned long>(host.starts),
        static_cast<unsigned long>(host.appends), static_cast<unsigned long>(host.stops),
        static_cast<unsigned long>(host.first_frames), static_cast<unsigned long>(host.tail_frames),
        stats.native_entries, stats.interpreter_entries, stats.fallbacks);
    if (!passed)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_script_sound_set_callback(context, 0, 0);
    fvm_context_destroy(context);
    fvm_swf_sound_mixer_close(host.mixer);
    return passed;
}
}


/* EN: Load the source-built SWF and its trace, then run both execution modes.
 * RU: Загрузить собранный из исходника SWF и трассу, выполнить оба режима. */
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
    const std::string path(argv[2]);
    const std::string filename = path.substr(path.find_last_of("/\\") + 1);
    const Scenario scenario = filename == "SoundDynamicTutorial.swf" ? Tutorial :
        filename == "SoundDynamicGateMovie.swf" ? Gate :
        filename == "SoundDynamicBadBlockMovie.swf" ? BadBlock : Stress;
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image, expected, scenario);
    const bool compiled = fvm_jit_available() && verify(runtime, FVM_EXECUTION_JIT, image, expected, scenario);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}

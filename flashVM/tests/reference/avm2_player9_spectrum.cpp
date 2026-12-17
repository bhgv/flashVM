/* Copyright (c) 2026 bhgv
 * EN: Use a deterministic protected stereo source to verify typed mixer output.
 * RU: Проверить типизированный вывод микшера на детерминированном защищённом стереоисточнике.
 */
#include "player9_movie.hpp"
#include "../../src/swf/sound_analysis.h"
#include "flashvm/jit.h"
#include <cstdlib>
#include <fstream>
#include <iterator>


namespace
{
using namespace avm2_test;

struct Host
{
    FVM_Object *root;  /* Borrowed fixture for the life of one playback. */
    unsigned int read; /* Successful query order within this fixture. */
};


/* EN: Supply a ramp, a constant stereo signal and then a protected window.
 * RU: Передать линейный сигнал, постоянное стерео и затем защищённое окно. */
FVM_Result snapshot(FVM_Object *root, FVM_SoundAnalysis *out, void *raw)
{
    Host &host = *static_cast<Host *>(raw);
    if (root != host.root || host.read >= 6U)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned int next = host.read++;
    if (next >= 4U)
    {
        out->restricted = 1;
    }
    else if (next)
    {
        for (size_t i = 0; i < FVM_SOUND_ANALYSIS_FRAMES; ++i)
        {
            out->pcm[2U * i] = next == 3U ? 8192 : static_cast<short>(i * 32U);
            out->pcm[2U * i + 1U] = next == 3U ? -4096 : static_cast<short>(-static_cast<long>(i) * 16);
        }
    }
    return FVM_OK;
}


/* EN: Execute one built SWF in the requested VM engine under an isolated provider.
 * RU: Запустить одну сборку SWF в выбранном движке с независимым поставщиком. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, "spectrum.swf");
    Host host = {movie.output.root, 0};
    if (result == FVM_OK)
    {
        result = fvm_sound_analysis_set(movie.context, snapshot, &host);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    const char *const traces[] = {"available false", "shape 2048 0 bigEndian", "wave left 0.001953125",
        "wave right -0.0009765625", "stretch 0.0009765625 0.0009765625 littleEndian",
        "fft left 1213 true 0", "fft right 1040", "restricted true", "denied 2122 1024 2048 1040", "null 2007"};
    return movie.match(mode, traces, sizeof(traces) / sizeof(*traces), result) && host.read == 6;
}
}


/* EN: Compare both supported VM engines with the same sample oracle.
 * RU: Сверить оба поддерживаемых движка ВМ с одним эталоном отсчётов. */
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

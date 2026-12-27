/* Copyright (c) 2026 bhgv
 * EN: Verify original FFT band translation and owner microphone PCM integration.
 * RU: Проверить перенос полос FFT и интеграцию PCM микрофона владельца.
 */
#include "../src/standard/microphone_spectral.hpp"
#include "../src/standard/microphone.hpp"
#include "../src/swf/script_sound.h"
#include "flashvm/standard.h"
#include "flashvm/property.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "spectral microphone line %d: %s\n", __LINE__, #condition); \
    std::exit(EXIT_FAILURE); } } while (0)
const double Pi = 3.1415926535897932384626433832795;
const unsigned int MaxSamples = FVM_MICROPHONE_SPECTRAL_MAX_FFT * 6U;


/* EN: Measure one DFT bin on an exact integer-cycle window.
 * RU: Измерить бин DFT на окне с целым числом периодов. */
double amplitude(const short *samples, unsigned int size, unsigned int bin)
{
    double real = 0, imag = 0;
    for (unsigned int i = 0; i < size; ++i)
    {
        const double phase = 2.0 * Pi * bin * i / size;
        real += samples[i] * std::cos(phase);
        imag += samples[i] * std::sin(phase);
    }
    return 2.0 * std::sqrt(real * real + imag * imag) / size;
}


/* EN: Generate two centered fifth-band tones and one output-band leakage tone.
 * RU: Создать два тона центров пятых полос и тон утечки третьей полосы. */
void signal(short *samples, unsigned int size, unsigned int count, bool leakage_only)
{
    for (unsigned int i = 0; i < count; ++i)
    {
        const double phase = 2.0 * Pi * i / size;
        const double v = leakage_only ? 12000.0 * std::cos(7.0 * phase) :
            6000.0 * std::cos(13.0 * phase) + 3000.0 * std::sin(28.0 * phase) +
            9000.0 * std::cos(7.0 * phase);
        samples[i] = static_cast<short>(v);
    }
}


/* EN: Confirm exact frequency relocation and rejection of the old/leakage bands.
 * RU: Проверить точный перенос частоты и подавление прежних/утекающих полос. */
void spectrum(const short *samples, unsigned int size)
{
    const double a = amplitude(samples, size, 7), b = amplitude(samples, size, 22);
    const double old1 = amplitude(samples, size, 13), old2 = amplitude(samples, size, 28);
    std::printf("FFT N=%u shifted amplitudes=%.2f/%.2f old bins=%.4f/%.4f\n", size, a, b, old1, old2);
    CHECK(a > 5900 && a < 6100 && b > 2900 && b < 3100);
    CHECK(old1 < 3 && old2 < 3);
    CHECK(amplitude(samples, size, 4) < 3 && amplitude(samples, size, 10) < 3);
}


/* EN: Verify partition-independent streaming and reset for each supported rate.
 * RU: Проверить независимость от разбиения блоков и сброс для всех частот. */
void pure(unsigned int rate)
{
    FVM_MicrophoneSpectral a, b;
    CHECK(a.configure(rate) && b.configure(rate));
    const unsigned int size = a.latency(), count = size * 6U;
    CHECK(size <= FVM_MICROPHONE_SPECTRAL_MAX_FFT && count <= MaxSamples);
    short first[MaxSamples], second[MaxSamples];
    signal(first, size, count, false);
    std::memcpy(second, first, count * sizeof(short));
    a.process(first, count);
    for (unsigned int offset = 0; offset < count;)
    {
        unsigned int chunk = 1U + offset % 379U;
        if (chunk > count - offset)
        {
            chunk = count - offset;
        }
        b.process(second + offset, chunk);
        offset += chunk;
    }
    CHECK(std::memcmp(first, second, count * sizeof(short)) == 0);
    for (unsigned int i = 0; i < size; ++i)
    {
        CHECK(!first[i]);
    }
    spectrum(first + size * 5U, size);
    CHECK(!a.configure(8000) && a.latency() == size);
    a.reset();
    signal(first, size, count, true);
    a.process(first, count);
    int peak = 0;
    for (unsigned int i = size * 4U; i < count; ++i)
    {
        int value = std::abs(static_cast<int>(first[i]));
        if (value > peak)
        {
            peak = value;
        }
    }
    std::printf("FFT N=%u output-band leakage peak=%d\n", size, peak);
    CHECK(peak <= 3);
    /* EN: Non-bin-centered leakage still falls inside the empty input band.
     * RU: Утечка между бинами всё равно попадает в пустую входную полосу. */
    a.reset();
    for (unsigned int i = 0; i < count; ++i)
    {
        first[i] = static_cast<short>(12000.0 * std::cos(2.0 * Pi * 7.25 * i / size));
    }
    a.process(first, count);
    peak = 0;
    for (unsigned int i = size * 4U; i < count; ++i)
    {
        const int magnitude = std::abs(static_cast<int>(first[i]));
        if (magnitude > peak)
        {
            peak = magnitude;
        }
    }
    std::printf("FFT N=%u off-bin leakage peak=%d\n", size, peak);
    CHECK(peak < 150);
}


/* EN: Store processed output through the actual owner microphone monitor.
 * RU: Удержать обработанный выход через реальный монитор микрофона. */
struct Monitor
{
    short pcm[MaxSamples];
    size_t count;
};

FVM_Result observe(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *command, void *data)
{
    Monitor &monitor = *static_cast<Monitor *>(data);
    if (command->operation == FVM_SCRIPT_SOUND_STOP)
    {
        return FVM_OK;
    }
    if (!command->pcm || command->pcm_channels != 1 || command->pcm_frames > MaxSamples - monitor.count)
    {
        return FVM_ERROR;
    }
    std::memcpy(monitor.pcm + monitor.count, command->pcm, command->pcm_frames * sizeof(short));
    monitor.count += command->pcm_frames;
    return FVM_OK;
}


/* EN: Submit original mono PCM in owner blocks, without a playback device.
 * RU: Передать исходный моно PCM блоками владельца без устройства вывода. */
void deliver(FVM_Context *context, unsigned int rate, unsigned int size, size_t count)
{
    short samples[MaxSamples];
    signal(samples, size, static_cast<unsigned int>(count), false);
    FVM_MediaFrame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.kind = FVM_MEDIA_AUDIO;
    frame.channels = 1;
    frame.sample_rate = rate;
    for (size_t offset = 0; offset < count;)
    {
        frame.samples = count - offset < 311U ? count - offset : 311U;
        frame.size = frame.samples * sizeof(short);
        frame.data = reinterpret_cast<const unsigned char *>(samples + offset);
        CHECK(fvm_avm1_microphone_frame(context, &frame) == FVM_OK);
        offset += frame.samples;
    }
}


/* EN: Exercise trusted host opt-in, no-op update, mute, rate change and revoke.
 * RU: Проверить запрос хоста, повторную установку, mute, частоту и отзыв. */
void capture()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    unsigned int mode = 99, latency = 99;
    CHECK(fvm_avm1_microphone_get_spectral_mode(context, &mode, &latency) == FVM_NOT_FOUND && mode == 99 && latency == 99);
    CHECK(fvm_avm1_microphone_set_spectral_mode(context, FVM_MICROPHONE_SPECTRAL_5_TO_3) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_set_microphone_source(context, "Original speech fixture") == FVM_OK);
    FVM_Value klass, mic, arg, result;
    CHECK(fvm_get_global(context, "Microphone", &klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT);
    CHECK(fvm_object_call(context, klass.object, "get", 0, 0, &mic) == FVM_OK && mic.type == FVM_VALUE_OBJECT);
    Monitor monitor;
    monitor.count = 0;
    CHECK(fvm_script_sound_set_streaming_callback(context, observe, &monitor) == FVM_OK);
    CHECK(fvm_microphone::set_monitor(*mic.object, true) == FVM_OK);
    CHECK(fvm_avm1_microphone_get_spectral_mode(context, &mode, &latency) == FVM_OK && mode == 0 && latency == 0);
    deliver(context, FVM_AVM1_MICROPHONE_DEFAULT_HZ, 512, 512);
    CHECK(monitor.count == 512 && amplitude(monitor.pcm, 512, 13) > 5900);
    CHECK(fvm_avm1_microphone_set_spectral_mode(context, FVM_MICROPHONE_SPECTRAL_5_TO_3) == FVM_OK);
    CHECK(fvm_avm1_microphone_get_spectral_mode(context, &mode, &latency) == FVM_OK && mode == 1 && latency == 512);
    CHECK(fvm_avm1_microphone_set_spectral_mode(context, 99) == FVM_INVALID_ARGUMENT);
    monitor.count = 0;
    deliver(context, FVM_AVM1_MICROPHONE_DEFAULT_HZ, 512, 512 * 3);
    CHECK(fvm_avm1_microphone_set_spectral_mode(context, FVM_MICROPHONE_SPECTRAL_5_TO_3) == FVM_OK);
    deliver(context, FVM_AVM1_MICROPHONE_DEFAULT_HZ, 512, 512 * 3);
    CHECK(monitor.count == 512 * 6);
    spectrum(monitor.pcm + 512 * 5, 512);
    CHECK(fvm_avm1_microphone_frame(context, 0) == FVM_OK);
    monitor.count = 0;
    deliver(context, FVM_AVM1_MICROPHONE_DEFAULT_HZ, 512, 512);
    for (size_t i = 0; i < monitor.count; ++i)
    {
        CHECK(!monitor.pcm[i]);
    }
    fvm_value_number(&arg, 22);
    CHECK(fvm_object_call(context, mic.object, "setRate", 1, &arg, &result) == FVM_OK);
    CHECK(fvm_avm1_microphone_get_spectral_mode(context, &mode, &latency) == FVM_OK && mode == 1 && latency == 1024);
    monitor.count = 0;
    deliver(context, FVM_AVM1_MICROPHONE_MEDIUM_HZ, 1024, 1024 * 6);
    spectrum(monitor.pcm + 1024 * 5, 1024);
    CHECK(fvm_avm1_microphone_set_spectral_mode(context, FVM_MICROPHONE_SPECTRAL_OFF) == FVM_OK);
    CHECK(fvm_avm1_microphone_get_spectral_mode(context, &mode, &latency) == FVM_OK && !mode && !latency);
    monitor.count = 0;
    deliver(context, FVM_AVM1_MICROPHONE_MEDIUM_HZ, 1024, 1024);
    CHECK(amplitude(monitor.pcm, 1024, 13) > 5900);
    CHECK(fvm_avm1_set_microphone_source(context, 0) == FVM_OK);
    CHECK(fvm_avm1_set_microphone_source(context, "New grant") == FVM_OK);
    CHECK(fvm_avm1_microphone_get_spectral_mode(context, &mode, &latency) == FVM_OK && !mode && !latency);
    CHECK(fvm_avm1_set_microphone_source(context, 0) == FVM_OK);
    CHECK(fvm_script_sound_set_streaming_callback(context, 0, 0) == FVM_OK);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
}
}


/* EN: Test real FFT behavior without external audio assets/devices.
 * RU: Проверить фактическое поведение FFT без внешнего аудио и устройств. */
int main()
{
    pure(FVM_AVM1_MICROPHONE_LOW_HZ);
    pure(FVM_AVM1_MICROPHONE_DEFAULT_HZ);
    pure(FVM_AVM1_MICROPHONE_MEDIUM_HZ);
    pure(FVM_AVM1_MICROPHONE_HIGH_HZ);
    capture();
    std::puts("PASS FFT fifth-to-third bands, phase, streaming, owner PCM and reset");
    return EXIT_SUCCESS;
}

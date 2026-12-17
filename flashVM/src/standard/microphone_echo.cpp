/* Copyright (c) 2026 bhgv
 * EN: Detect correlated playback leakage and reduce only the captured signal.
 * RU: Обнаружить попадание звука воспроизведения и ослабить только захваченный сигнал.
 */
#include "microphone_echo.h"
#include <cstring>

namespace
{
const size_t MinWindow = 32U;         /* Reject estimates shorter than eight milliseconds. */
const double MinEnergy = 4096.0;     /* Ignore reference and input quieter than 64 PCM units RMS. */
const double MinCoherence = 0.81;    /* Require an absolute normalized correlation of at least 0.9. */


/* EN: Average rational intervals of native S16 into one low-bandwidth comparison window.
 * RU: Усреднить рациональные интервалы S16 в одно окно для сравнения. */
void downsample(const unsigned char *data, size_t count, unsigned int rate, double *out)
{
    size_t start = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const size_t end = (i + 1U) * rate / FVM_MICROPHONE_ECHO_RATE;
        long sum = 0;
        for (size_t j = start; j < end; ++j)
        {
            short sample;
            std::memcpy(&sample, data + j * sizeof(sample), sizeof(sample));
            sum += sample;
        }
        out[i] = static_cast<double>(sum) / (end - start);
        start = end;
    }
}
}


/* EN/RU: See microphone_echo.h. / См. microphone_echo.h. */
double fvm_microphone_echo_gain(const unsigned char *data, size_t frames, unsigned int rate,
    const FVM_MicrophoneReference *reference)
{
    if (!reference || rate < FVM_MICROPHONE_ECHO_RATE || frames > FVM_AVM1_MICROPHONE_MAX_SAMPLES)
    {
        return 1.0;
    }
    const size_t available = frames * FVM_MICROPHONE_ECHO_RATE / rate;
    const size_t count = available < FVM_MICROPHONE_ECHO_WINDOW ? available : FVM_MICROPHONE_ECHO_WINDOW;
    if (count < MinWindow || reference->count < count || reference->count > FVM_MICROPHONE_ECHO_HISTORY)
    {
        return 1.0;
    }

    double input[FVM_MICROPHONE_ECHO_WINDOW], sum = 0, power = 0;
    downsample(data, count, rate, input);
    for (size_t i = 0; i < count; ++i)
    {
        sum += input[i];
        power += input[i] * input[i];
    }
    const double input_energy = power - sum * sum / count;
    if (input_energy < MinEnergy * count)
    {
        return 1.0;
    }
    const double mean = sum / count;
    for (size_t i = 0; i < count; ++i)
    {
        input[i] -= mean;
    }

    for (size_t offset = 0; offset + count <= reference->count; ++offset)
    {
        double far_sum = 0, far_power = 0, dot = 0;
        for (size_t i = 0; i < count; ++i)
        {
            const double sample = reference->samples[offset + i];
            far_sum += sample;
            far_power += sample * sample;
            dot += input[i] * sample;
        }
        const double far_energy = far_power - far_sum * far_sum / count;
        if (far_energy >= input_energy && dot * dot >= MinCoherence * far_energy * input_energy)
        {
            return FVM_MICROPHONE_ECHO_FLOOR;
        }
    }
    return 1.0;
}

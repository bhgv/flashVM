/* Copyright (c) 2026 bhgv
 * EN: Apply requested microphone gain and smooth changes in suppression.
 * RU: Применять усиление микрофона и плавное изменение подавления эха.
 */


#define FVM_MICROPHONE_ECHO_RAMP_DIVISOR 333U /* Approximately three milliseconds per full gain transition. */


/* EN: Process one bounded microphone block, returning the adjusted activity peak.
 * RU: Обработать блок микрофона и вернуть итоговый пик активности. */
double adjusted(const FVM_MediaFrame &frame, State &source, const FVM_MicrophoneReference *reference, short *out)
{
    int peak = 0;
    const int gain = static_cast<int>(source.gain);
    const bool suppress = legacy_echo_enabled(source);
    const size_t window = (FVM_MICROPHONE_ECHO_WINDOW * frame.sample_rate + FVM_MICROPHONE_ECHO_RATE - 1U) /
        FVM_MICROPHONE_ECHO_RATE;
    const double step = (1.0 - FVM_MICROPHONE_ECHO_FLOOR) * FVM_MICROPHONE_ECHO_RAMP_DIVISOR / frame.sample_rate;
    for (size_t offset = 0; offset < frame.samples;)
    {
        const size_t remaining = frame.samples - offset;
        const size_t count = suppress && window < remaining ? window : remaining;
        const unsigned char *input_bytes = frame.data + offset * sizeof(short);
        const double target = suppress ? fvm_microphone_echo_gain(input_bytes, count, frame.sample_rate, reference) : 1;
        for (size_t i = 0; i < count; ++i)
        {
            short input;
            std::memcpy(&input, input_bytes + i * sizeof(input), sizeof(input));
            if (source.echo_gain > target)
            {
                source.echo_gain = source.echo_gain - target > step ? source.echo_gain - step : target;
            }
            else if (source.echo_gain < target)
            {
                source.echo_gain = target - source.echo_gain > step ? source.echo_gain + step : target;
            }
            const int amplified = static_cast<int>((static_cast<int>(input) * gain /
                static_cast<int>(unit_gain)) * source.echo_gain);
            const int sample = amplified < s16_min ? s16_min : amplified > s16_max ? s16_max : amplified;
            out[offset + i] = static_cast<short>(sample);
            const int magnitude = sample < 0 ? -sample : sample;
            if (magnitude > peak)
            {
                peak = magnitude;
            }
        }
        offset += count;
    }
    return peak * max_level / -s16_min;
}

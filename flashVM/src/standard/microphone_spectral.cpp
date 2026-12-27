/* Copyright (c) 2026 bhgv
 * EN: FFT band separation: repeat each five bands, map fifth into third.
 * RU: Спектральное разделение FFT: в группе пяти перенос пятой полосы в третью.
 */
#include "microphone_spectral.hpp"
#include <cmath>
#include <cstring>

namespace
{
const double Pi = 3.1415926535897932384626433832795; /* EN/RU: FFT angles / Углы. */
const unsigned int Overlap = 4U; /* 75% overlap / Перекрытие 75%. */
const double HannNormalization = 2.0 / 3.0; /* Four squared periodic Hann windows / Нормировка. */
const int MinimumPCM = -32768; /* Signed S16 lower bound / Мин. S16. */
const int MaximumPCM = 32767; /* Signed S16 upper bound / Макс. S16. */


/* EN: Preserve roughly 46 ms window duration at the supported capture rates.
 * RU: Сохранять длительность окна около 46 мс при допустимых частотах захвата. */
unsigned int fft_size(unsigned int rate)
{
    switch (rate)
    {
        case FVM_AVM1_MICROPHONE_LOW_HZ: return 256U;
        case FVM_AVM1_MICROPHONE_DEFAULT_HZ: return 512U;
        case FVM_AVM1_MICROPHONE_MEDIUM_HZ: return 1024U;
        case FVM_AVM1_MICROPHONE_HIGH_HZ: return FVM_MICROPHONE_SPECTRAL_MAX_FFT;
        default: return 0;
    }
}


/* EN: Saturate the real overlap-add output before converting to signed PCM.
 * RU: Ограничить результат overlap-add перед преобразованием в PCM. */
short pcm(double value)
{
    if (value >= MaximumPCM)
    {
        return MaximumPCM;
    }
    if (value <= MinimumPCM)
    {
        return MinimumPCM;
    }
    return static_cast<short>(value >= 0 ? value + 0.5 : value - 0.5);
}
}


/* EN/RU: See microphone_spectral.hpp. / См. microphone_spectral.hpp. */
FVM_MicrophoneSpectral::FVM_MicrophoneSpectral()
    : size_(0), cursor_(0), hop_(0), warmup_(0), negative_(false)
{
}


/* EN/RU: See microphone_spectral.hpp. / См. microphone_spectral.hpp. */
bool FVM_MicrophoneSpectral::configure(unsigned int rate)
{
    const unsigned int size = fft_size(rate);
    if (!size)
    {
        return false;
    }
    size_ = size;
    for (unsigned int i = 0; i < size_; ++i)
    {
        const double angle = 2.0 * Pi * i / size_;
        window_[i] = 0.5 - 0.5 * std::cos(angle);
        if (i < size_ / 2U)
        {
            cosine_[i] = std::cos(angle);
            sine_[i] = std::sin(angle);
        }
    }
    reset();
    return true;
}


/* EN/RU: See microphone_spectral.hpp. / См. microphone_spectral.hpp. */
void FVM_MicrophoneSpectral::reset()
{
    cursor_ = hop_ = 0;
    warmup_ = size_;
    negative_ = false;
    std::memset(input_, 0, sizeof(input_));
    std::memset(output_, 0, sizeof(output_));
}


/* EN/RU: See microphone_spectral.hpp. / См. microphone_spectral.hpp. */
void FVM_MicrophoneSpectral::transform(bool inverse)
{
    unsigned int j = 0;
    for (unsigned int i = 1; i < size_; ++i)
    {
        unsigned int bit = size_ / 2U;
        while (j & bit)
        {
            j ^= bit;
            bit >>= 1U;
        }
        j ^= bit;
        if (i < j)
        {
            double temp = real_[i]; real_[i] = real_[j]; real_[j] = temp;
            temp = imag_[i]; imag_[i] = imag_[j]; imag_[j] = temp;
        }
    }
    for (unsigned int span = 2; span <= size_; span *= 2U)
    {
        const unsigned int half = span / 2U;
        const unsigned int stride = size_ / span;
        for (unsigned int base = 0; base < size_; base += span)
        {
            for (unsigned int k = 0; k < half; ++k)
            {
                const unsigned int a = base + k, b = a + half, angle = k * stride;
                const double c = cosine_[angle], s = inverse ? sine_[angle] : -sine_[angle];
                const double r = real_[b] * c - imag_[b] * s;
                const double im = real_[b] * s + imag_[b] * c;
                real_[b] = real_[a] - r; imag_[b] = imag_[a] - im;
                real_[a] += r; imag_[a] += im;
            }
        }
    }
    if (inverse)
    {
        for (unsigned int i = 0; i < size_; ++i)
        {
            real_[i] /= size_;
            imag_[i] /= size_;
        }
    }
}


/* EN/RU: See microphone_spectral.hpp. / См. microphone_spectral.hpp. */
void FVM_MicrophoneSpectral::window_step()
{
    for (unsigned int i = 0; i < size_; ++i)
    {
        real_[i] = input_[(cursor_ + i) % size_] * window_[i];
        imag_[i] = 0;
    }
    transform(false);
    const unsigned int half = size_ / 2U;
    const unsigned int band = FVM_MICROPHONE_SPECTRAL_BINS_PER_BAND;
    const unsigned int shift = (FVM_MICROPHONE_SPECTRAL_INPUT_BAND -
        FVM_MICROPHONE_SPECTRAL_OUTPUT_BAND) * band;
    /* EN: Shift downward by 2*band bins. For a quarter-window hop this is
     * an alternating sign when band is odd; correct the global oscillator phase.
     * RU: Сдвиг вниз на 2*band бинов. При шаге N/4 нечётный band меняет знак;
     * скорректировать фазу глобального осциллятора. */
    const double sign = (band & 1U) && negative_ ? -1.0 : 1.0;
    real_[0] = imag_[0] = real_[half] = imag_[half] = 0;
    for (unsigned int k = 1; k < half; ++k)
    {
        /* EN: Read the higher source bin before overwriting it; mirror the
         * positive bins for a real-valued inverse transform. All other bins vanish.
         * RU: Прочитать старший бин до перезаписи; зеркалировать для реального IFFT.
         * Все остальные бины обнулить. */
        const bool selected = (k / band) % FVM_MICROPHONE_SPECTRAL_GROUP_BANDS ==
            FVM_MICROPHONE_SPECTRAL_OUTPUT_BAND && k + shift < half;
        const double r = selected ? sign * real_[k + shift] : 0;
        const double im = selected ? sign * imag_[k + shift] : 0;
        real_[k] = real_[size_ - k] = r;
        imag_[k] = im;
        imag_[size_ - k] = -im;
    }
    transform(true);
    for (unsigned int i = 0; i < size_; ++i)
    {
        output_[(cursor_ + i) % size_] += real_[i] * window_[i] * HannNormalization;
    }
}


/* EN/RU: See microphone_spectral.hpp. / См. microphone_spectral.hpp. */
int FVM_MicrophoneSpectral::process(short *samples, size_t count)
{
    int peak = 0;
    for (size_t i = 0; i < count; ++i)
    {
        if (size_)
        {
            const double value = output_[cursor_];
            output_[cursor_] = 0;
            input_[cursor_] = samples[i];
            cursor_ = (cursor_ + 1U) % size_;
            samples[i] = warmup_ ? 0 : pcm(value);
            if (warmup_)
            {
                --warmup_;
            }
            if (++hop_ == size_ / Overlap)
            {
                hop_ = 0;
                negative_ = !negative_;
                window_step();
            }
        }
        const int magnitude = samples[i] < 0 ? -static_cast<int>(samples[i]) : samples[i];
        if (magnitude > peak)
        {
            peak = magnitude;
        }
    }
    return peak;
}

/* Copyright (c) 2026 bhgv
 * [GC:] EN: Export admitted mixer samples to a typed AS3 ByteArray.
 * RU: Запись разрешённых отсчётов микшера в типизированный ByteArray AS3.
 */
#include "activation.hpp"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "../swf/sound_analysis.h"
#include <cmath>
#include <cstring>

#define FVM_SOUND_ANALYSIS_FFT 2048U /* Complex transform length, including zero padding. */
#define FVM_SOUND_ANALYSIS_FLOAT_BYTES 4U /* AS3 writeFloat wire width. */
#define FVM_SOUND_ANALYSIS_S16_SCALE 32768.0 /* Native negative full scale. */
#define FVM_SOUND_ANALYSIS_DENIED 2122U /* SecurityError for unavailable audio samples. */

namespace fvm_avm2
{
namespace
{
struct Complex
{
    double real;      /* Real component. */
    double imaginary; /* Quadrature component. */
};


/* EN: Transform one interleaved channel into real and quadrature frequency coefficients.
 * RU: Преобразовать чередующийся канал в действительные и квадратурные коэффициенты частот. */
void transform(fvm_detail::vector<Complex> &bins, const short *pcm, size_t channel)
{
    size_t reversed = 0;
    for (size_t i = 0; i < FVM_SOUND_ANALYSIS_FFT; ++i)
    {
        bins[reversed].real = i < FVM_SOUND_ANALYSIS_FRAMES ?
            pcm[i * FVM_SOUND_ANALYSIS_CHANNELS + channel] / FVM_SOUND_ANALYSIS_S16_SCALE : 0;
        bins[reversed].imaginary = 0;
        if (i + 1U < FVM_SOUND_ANALYSIS_FFT)
        {
            size_t bit = FVM_SOUND_ANALYSIS_FFT / 2U;
            while (reversed & bit)
            {
                reversed ^= bit;
                bit /= 2U;
            }
            reversed |= bit;
        }
    }

    const double circle = 6.28318530717958647692;
    for (size_t width = 2; width <= FVM_SOUND_ANALYSIS_FFT; width *= 2U)
    {
        const size_t half = width / 2U;
        for (size_t j = 0; j < half; ++j)
        {
            const double angle = -circle * j / width;
            const double cosine = std::cos(angle), sine = std::sin(angle);
            for (size_t left = j; left < FVM_SOUND_ANALYSIS_FFT; left += width)
            {
                Complex &a = bins[left];
                Complex &b = bins[left + half];
                const double real = b.real * cosine - b.imaginary * sine;
                const double imaginary = b.real * sine + b.imaginary * cosine;
                b.real = a.real - real;
                b.imaginary = a.imaginary - imaginary;
                a.real += real;
                a.imaginary += imaginary;
            }
        }
    }
}


/* EN: Prepare a complete result in the receiving byte order before replacing its buffer.
 * RU: Подготовить результат в порядке байтов получателя перед заменой его буфера. */
FVM_Result write_spectrum(Script &script, ByteArray &out, const FVM_SoundAnalysis &sample, bool fft, long stretch)
{
    Bytes result;
    const size_t count = FVM_SOUND_ANALYSIS_BINS * FVM_SOUND_ANALYSIS_CHANNELS;
    const FVM_Result status = resize_byte_array(script, result, count * FVM_SOUND_ANALYSIS_FLOAT_BYTES);
    if (status != FVM_OK)
    {
        return status;
    }
    const size_t repeats = stretch > 2 ? static_cast<size_t>(stretch - 1) : 1U;
    fvm_detail::vector<Complex> bins(fft ? FVM_SOUND_ANALYSIS_FFT : 0);
    for (size_t channel = 0; channel < FVM_SOUND_ANALYSIS_CHANNELS; ++channel)
    {
        if (fft)
        {
            transform(bins, sample.pcm, channel);
        }
        for (size_t i = 0; i < FVM_SOUND_ANALYSIS_BINS; ++i)
        {
            const size_t index = stretch == 0 ? 2U * i : i / repeats;
            float value;
            if (fft)
            {
                const double magnitude = std::fabs(bins[index].real);
                value = magnitude > 1 ? static_cast<float>(std::log(magnitude) * 0.25) : 0;
            }
            else
            {
                value = static_cast<float>(sample.pcm[index * FVM_SOUND_ANALYSIS_CHANNELS + channel] /
                    FVM_SOUND_ANALYSIS_S16_SCALE);
            }
            uint32_t wire;
            std::memcpy(&wire, &value, sizeof(wire));
            const size_t at = (channel * FVM_SOUND_ANALYSIS_BINS + i) * FVM_SOUND_ANALYSIS_FLOAT_BYTES;
            write_byte_word(result.begin() + at, FVM_SOUND_ANALYSIS_FLOAT_BYTES, out.little, wire);
        }
    }
    out.data.swap(result);
    out.position = 0;
    return FVM_OK;
}
}


/* [GC:] EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Result ServiceOperation::call_spectrum(bool measure, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if ((measure && (!count || count > 3)) || (!measure && count))
    {
        return raise_error(context, NativeArgumentError, "Invalid SoundMixer arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    ByteArray *bytes = 0;
    FVM_Value fft, stretch;
    fvm_value_boolean(&fft, 0);
    fvm_value_number(&stretch, 0);
    if (measure)
    {
        FVM_Value target = args[0];
        FVM_Result status = frame_.coerce_operand(target, ByteArrayType, FVM_AVM2_NO_CLASS);
        if (status == FVM_OK && count > 1)
        {
            fft = args[1];
            status = frame_.coerce_operand(fft, BooleanType, FVM_AVM2_NO_CLASS);
        }
        if (status == FVM_OK && count > 2)
        {
            stretch = args[2];
            status = frame_.coerce_operand(stretch, IntType, FVM_AVM2_NO_CLASS);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        bytes = byte_array(context, target);
        if (!bytes)
        {
            return raise_error(context, NativeTypeError, "SoundMixer output array is null", FVM_AVM2_DISPLAY_NULL_ARGUMENT);
        }
    }

    FVM_SoundAnalysis samples = {};
    if (context->sound_analysis)
    {
        const FVM_Result status = context->sound_analysis(frame_.script_.root, &samples, context->sound_analysis_userdata);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (!measure)
    {
        fvm_value_boolean(&out, samples.restricted);
        return FVM_OK;
    }
    if (samples.restricted)
    {
        return raise_error(context, NativeSecurityError, "SoundMixer cannot access this mix", FVM_SOUND_ANALYSIS_DENIED);
    }
    fvm_value_undefined(&out);
    return write_spectrum(frame_.script_, *bytes, samples, fft.boolean != 0, static_cast<long>(stretch.number));
}
}

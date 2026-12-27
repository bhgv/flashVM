/* Copyright (c) 2026 bhgv
 * EN: Shared FFT planning, permutation, dispatch and inverse normalization.
 * RU: Общий план FFT, перестановка, диспетчеризация и нормировка IFFT.
 */
#include "fft_plan.hpp"
#include <cmath>

namespace
{
const double Circle = 6.283185307179586476925286766559; /* 2*pi / Полный оборот. */
}


/* EN/RU: See fft_plan.hpp / См. fft_plan.hpp. */
FVM_FFTPlan::FVM_FFTPlan(unsigned int backend)
    : backend_(backend == FVM_ACCELERATION_AUTO ? fvm_port_detect_acceleration() : backend),
      length_(0)
{
}


/* EN/RU: See fft_plan.hpp / См. fft_plan.hpp. */
bool FVM_FFTPlan::configure(unsigned int length)
{
    if (length < 2U || length > FVM_FFT_MAX_LENGTH || (length & (length - 1U)))
    {
        return false;
    }
    if (length == length_)
    {
        return true;
    }
    length_ = length;
    unsigned int reverse = 0;
    for (unsigned int i = 0; i < length_; ++i)
    {
        reversed_[i] = reverse;
        if (i + 1U < length_)
        {
            unsigned int bit = length_ / 2U;
            while (reverse & bit)
            {
                reverse ^= bit;
                bit >>= 1U;
            }
            reverse ^= bit;
        }
    }
    for (unsigned int half = 1; half < length_; half *= 2U)
    {
        const unsigned int stride = length_ / (2U * half);
        for (unsigned int k = 0; k < half; ++k)
        {
            const double angle = Circle * (k * stride) / length_;
            cosine_[half - 1U + k] = std::cos(angle);
            sine_[half - 1U + k] = std::sin(angle);
        }
    }
    return true;
}


/* EN/RU: See fft_plan.hpp / См. fft_plan.hpp. */
bool FVM_FFTPlan::transform(double *real, double *imag, bool inverse) const
{
    if (!length_ || !real || !imag || real == imag)
    {
        return false;
    }
    for (unsigned int i = 0; i < length_; ++i)
    {
        const unsigned int j = reversed_[i];
        if (i < j)
        {
            const double r = real[i], im = imag[i];
            real[i] = real[j];
            imag[i] = imag[j];
            real[j] = r;
            imag[j] = im;
        }
    }
    for (unsigned int half = 1; half < length_; half *= 2U)
    {
        fvm_port_fft_stage(backend_, real, imag, length_, half,
            cosine_ + half - 1U, sine_ + half - 1U, inverse);
    }
    if (inverse)
    {
        for (unsigned int i = 0; i < length_; ++i)
        {
            real[i] /= length_;
            imag[i] /= length_;
        }
    }
    return true;
}

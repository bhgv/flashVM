/* Copyright (c) 2026 bhgv
 * EN: Common bounded complex FFT plan, independent of audio stream ownership.
 * RU: Общий ограниченный план комплексного FFT, независимый от аудиопотока.
 */
#ifndef FVM_FFT_PLAN_HPP
#define FVM_FFT_PLAN_HPP
#include "../../ports/compute_acceleration.h"

struct FVM_ComputeState; /* Runtime-owned adapter selection / Выбор среды. */
struct FVM_FFTScratch; /* Optional transactional output / Временный выход. */

#define FVM_FFT_MAX_LENGTH 2048U /* Largest shared radix-two plan / Макс. план. */


/* EN: Cache bit reversal and weights for scalar/SIMD or admitted device FFT.
 * One plan belongs to one owner; concurrent transforms need separate plans.
 * RU: Кэш перестановки битов и коэффициентов scalar/SIMD или допущенного FFT.
 * План у одного владельца; для одновременных FFT нужны разные планы. */
class FVM_FFTPlan
{
public:
    /* EN: CPU backend must be detected for this system, or AUTO.
     * RU: Backend должен быть проверен для системы, либо AUTO. */
    explicit FVM_FFTPlan(unsigned int backend = FVM_ACCELERATION_AUTO,
        const FVM_ComputeState *compute = 0);

    /* EN: Release optional scratch / RU: Освободить временный выход. */
    ~FVM_FFTPlan();

    /* EN: Prepare power-of-two length [2,2048]; false preserves old plan.
     * RU: Подготовить длину степени двойки [2,2048]; ошибка сохраняет план. */
    bool configure(unsigned int length);

    /* EN: Transform separate real/imag arrays of configured length in-place;
     * inverse divides by length. False on unconfigured/null/identical arrays.
     * RU: FFT раздельных массивов настроенной длины на месте; IFFT делит на
     * длину. Ошибка при пустом плане/null/совпадении массивов. */
    bool transform(double *real, double *imag, bool inverse) const;

    /* EN: Return chosen CPU backend / RU: Выбранный CPU backend. */
    unsigned int backend() const { return backend_; }

private:
    unsigned int backend_; /* Detected immutable backend / Выбранный backend. */
    unsigned int length_; /* Current power of two / Текущая длина. */
    const FVM_ComputeState *compute_; /* Borrowed runtime state / Среда. */
    FVM_FFTScratch *scratch_; /* Owned optional output / Временный выход. */
    unsigned int reversed_[FVM_FFT_MAX_LENGTH]; /* Bit reversal / Перестановка. */
    double cosine_[FVM_FFT_MAX_LENGTH - 1U]; /* Packed stage cos / Косинусы. */
    double sine_[FVM_FFT_MAX_LENGTH - 1U]; /* Packed stage sin / Синусы. */
    FVM_FFTPlan(const FVM_FFTPlan &); /* Noncopyable / Не копировать. */
    FVM_FFTPlan &operator=(const FVM_FFTPlan &);
};
#endif

/* Copyright (c) 2026 bhgv
 * EN: Immutable admitted compute adapters owned by a runtime.
 * RU: Неизменные допущенные вычислительные адаптеры среды.
 */
#ifndef FVM_COMPUTE_PROVIDER_HPP
#define FVM_COMPUTE_PROVIDER_HPP
#include "flashvm/compute_provider.h"

struct FVM_OpenCLCompute; /* Optional private platform adapter / OpenCL. */


/* EN: Shared selection, no host buffers retained. / RU: Выбор без заимствования буферов. */
struct FVM_ComputeState
{
    unsigned int capabilities; /* Admitted operations / Допущенные операции. */
    unsigned int fft_lengths; /* Union bit log2(length) / Общая маска. */
    unsigned int host_lengths; /* Admitted host FFT lengths / Размеры хоста. */
    unsigned int opencl_lengths; /* Admitted OpenCL sizes / Размеры OpenCL. */
    size_t min_copy; /* Lower DMA threshold / Нижний порог. */
    FVM_ComputeProvider provider; /* Copied host table / Копия таблицы. */
    FVM_OpenCLCompute *opencl; /* Owned device session or null / Сессия GPU. */
};


/* EN: Validate structural callback table without running user code.
 * RU: Проверить структуру таблицы без вызова хоста. */
bool fvm_compute_provider_valid(const FVM_ComputeProvider *provider);

/* EN: Probe and test host/OpenCL providers, return null if unavailable/OOM.
 * RU: Проверить адаптеры; null при отсутствии или нехватке памяти. */
FVM_ComputeState *fvm_compute_start(const FVM_ComputeProvider *provider,
    unsigned int cpu_backend);

/* EN: Destroy runtime-owned GPU resources, not host userdata.
 * RU: Удалить ресурсы GPU среды, не userdata хоста. */
void fvm_compute_stop(FVM_ComputeState *state);

/* EN: Test whether this specific valid FFT length was admitted.
 * RU: Проверить допуск конкретной допустимой длины FFT. */
bool fvm_compute_can_fft(const FVM_ComputeState *state, unsigned int length);

/* EN: Try admitted FFT into separate output; false requests CPU fallback.
 * RU: FFT в отдельный выход; false требует резерва CPU. */
bool fvm_compute_fft(const FVM_ComputeState *state, unsigned int length, bool inverse,
    const double *real, const double *imag, double *out_real, double *out_imag);

/* EN: Try admitted synchronous disjoint DMA copy, false requests CPU replay.
 * RU: Попытка синхронного DMA непересекающихся диапазонов; false — CPU. */
bool fvm_compute_copy(const FVM_ComputeState *state, void *destination,
    const void *source, size_t size);
#endif

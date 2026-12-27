/* Copyright (c) 2026 bhgv
 * EN: Optional runtime OpenCL GPU/accelerator adapter; no CPU platform claim.
 * RU: Необязательный OpenCL GPU/accelerator адаптер при запуске.
 */
#ifndef FVM_COMPUTE_OPENCL_H
#define FVM_COMPUTE_OPENCL_H
#include "flashvm/compute_provider.h"
struct FVM_OpenCLCompute; /* Private device resources / Закрытые ресурсы. */

/* EN: Load the system driver, find FP64 GPU/accelerator and compile kernel.
 * Null on unavailable/unsupported; caller owns a success.
 * RU: Загрузить драйвер, найти FP64 GPU/accelerator и собрать kernel.
 * Null при отсутствии; успех принадлежит вызывающему. */
FVM_OpenCLCompute *fvm_opencl_compute_start();

/* EN: Release optional device session. / RU: Освободить сессию устройства. */
void fvm_opencl_compute_stop(FVM_OpenCLCompute *state);

/* EN: Try synchronous GPU FFT, fail if busy or driver error; no retained host pointers.
 * RU: Синхронный GPU FFT; отказ при занятости или ошибке, не хранить указатели. */
FVM_Result fvm_opencl_compute_fft(FVM_OpenCLCompute *state, unsigned int length,
    int inverse, const double *real, const double *imag, double *out_real, double *out_imag);
#endif

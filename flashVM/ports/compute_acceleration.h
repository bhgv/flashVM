/* Copyright (c) 2026 bhgv
 * EN: Internal CPU detector and SIMD kernels; never expose unchecked ISA.
 * RU: Внутренний детектор CPU и SIMD-ядра; без запуска непроверенных ISA.
 */
#ifndef FVM_COMPUTE_ACCELERATION_H
#define FVM_COMPUTE_ACCELERATION_H
#include "flashvm/acceleration.h"

#define FVM_ACCELERATION_AUTO 255U /* Internal automatic selection / Автовыбор. */
#define FVM_VECTOR_COPY_MIN 256U /* Start SIMD for bulk nonoverlap / Мин. объём SIMD. */
#define FVM_VECTOR_COPY_MAX 8192U /* Larger transfers use libc / Большие — libc. */

/* EN: Detect a supported compiled backend on the current system.
 * RU: Найти поддерживаемый собранный backend текущей системы. */
unsigned int fvm_port_detect_acceleration();

/* EN: Compare explicit vector copies with libc at startup on bounded buffers.
 * RU: Сравнить SIMD и libc при старте на ограниченных буферах. */
unsigned int fvm_port_select_copy_backend(unsigned int detected);

/* EN: One radix-two stage over split complex arrays; half=butterflies/block.
 * cosine/sine contain half positive-angle twiddles. Valid plan required.
 * RU: Один этап radix-2 над раздельными массивами; half — размер полу-блока.
 * cosine/sine содержат half коэффициентов положительного угла. */
void fvm_port_fft_stage(unsigned int backend, double *real, double *imag,
    unsigned int length, unsigned int half, const double *cosine,
    const double *sine, bool inverse);

/* EN: Copy prevalidated disjoint ranges through the selected CPU backend.
 * RU: Копировать проверенные непересекающиеся диапазоны выбранным CPU. */
void fvm_port_copy_disjoint(unsigned int backend, void *destination,
    const void *source, size_t size);

#endif
